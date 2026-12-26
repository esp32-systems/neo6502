// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_firmware.cpp
//      Purpose :   What the Neo6502's firmware needs from the hardware, and is asked to do
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      components/firmware is the Neo6502 firmware's own code, which does all of the API. This is what is under it, instead of a
//      Pico's : files, keys, the clock, and the colours. The rest of the emulator is C, and only uses the FW functions.
//
//      Its files are in /neo6502 on the board's card, or all of the PC's storage, and can't be anywhere else.
//

#include "common.h"
#include "interface/kbdcodes.h"
#include "neo_module.h"

extern "C" {
#include "storage_module.h"
}

// *******************************************************************************************
//
//                                  What the emulator asks for
//
// *******************************************************************************************

static uint32_t colours[256],colourVersion = 0;
static int frameCount = 0,locale = 0;

static const char *locales[NEO_LOCALES] = { "US","GB","CH","DE","FI","FR","IT","SW" };

const char *FWLocaleName(int n) { return locales[n]; }
void FWSetLocale(int n) { if (n >= 0 && n < NEO_LOCALES) locale = n; }
int FWGetLocale(void) { return locale; }

static std::string current;                                                         // The directory : "", or "/games"

void FWReset(void) {
    static bool isStarted = false;
    SNDResetAll();
    FISCloseFileHandle(0xFF);FISCloseDir();current = "";
    if (isStarted) LOCSetLocale(locales[locale][0],locales[locale][1]);             // (It says so, before the screen is cleared.)
    isStarted = true;
    memset(cpuMemory,0,MEMORY_SIZE);memset(gfxObjectMemory,0,GFX_MEMORY_SIZE);
    DSPReset();
}

void FWCommand(void) { DSPHandler(cpuMemory + CONTROLPORT,cpuMemory); }
void FWTick(void) { TICKProcess(); }
void FWFrame(void) { frameCount++;KBDCheckTimer(); }
void FWKey(bool isDown,uint8_t code,uint8_t modifiers) { KBDEvent(isDown,code,modifiers); }
bool FWWantsKey(void) { return !KBDIsKeyAvailable(); }
void FWType(uint8_t c) { KBDInsertQueue(c); }
int FWSample(void) { return SNDGetNextSample(); }
const uint32_t *FWPalette(uint32_t *version) { *version = __atomic_load_n(&colourVersion,__ATOMIC_ACQUIRE);return colours; }

void FWMouse(int dx,int dy,int buttons,int wheel) {
    MSEEnableMouse();
    for (;dx != 0 || dy != 0;) {                                                    // It takes 8 bits at a time.
        const int x = std::max(-127,std::min(127,dx)),y = std::max(-127,std::min(127,dy));
        MSEOffsetPosition(x,y);
        dx -= x;dy -= y;
    }
    MSEUpdateButtonState(buttons);
    if (wheel != 0) MSEUpdateScrollWheel(wheel);
}

const uint8_t *FWCursor(int *x,int *y) {
    uint16_t px,py;
    uint8_t xHit,yHit;
    if (!MSEGetCursorDrawInformation(&px,&py)) return NULL;
    const uint8_t *image = CURGetCurrent(&xHit,&yHit);
    *x = px - xHit;*y = py - yHit;
    return image;
}

//
//      A program is a .NEO file, which says where it goes and starts, or a BASIC program.
//
static const uint8_t *loading,*loadingEnd;
static uint8_t _LoadByte(uint8_t *command) { return (loading < loadingEnd) ? *loading++ : 0; }

bool FWLoad(const uint8_t *data,int size) {
    uint16_t start = 0x806;                                                         // BASIC's : run what is there.
    if (size > 8 && data[0] == 0x03 && data[1] == 'N' && data[2] == 'E' && data[3] == 'O') {
        bool more = true;
        if ((data[6] | (data[7] << 8)) != 0xFFFF) start = data[6] | (data[7] << 8);
        loading = data + 8;loadingEnd = data + size;
        while (more && loading < loadingEnd) if (FIOReadBlock(_LoadByte,NULL,&more) != 0) return false;
    } else {
        const int page = cpuMemory[0x820] | (cpuMemory[0x821] << 8);
        if (page + size > CONTROLPORT) return false;
        memcpy(cpuMemory + page,data,size);
    }
    cpuMemory[0xFFFC] = start & 0xFF;cpuMemory[0xFFFD] = start >> 8;
    return true;
}

// *******************************************************************************************
//
//                                      The hardware
//
// *******************************************************************************************

void ResetSystem(void) { NEOAskReset(); }
uint32_t TMRRead(void) { return (uint32_t)(NEOClock() / (NEO_CLOCK / 100)); }
int RNDGetFrameCount(void) { return frameCount; }
void RNDStartMode0(struct GraphicsMode *gMode) { }

void RNDSetPalette(uint8_t colour,uint8_t r,uint8_t g,uint8_t b) {
    const uint32_t c = (r << 16) | (g << 8) | b;
    if (colours[colour] == c) return;
    colours[colour] = c;
    __atomic_store_n(&colourVersion,colourVersion + 1,__ATOMIC_RELEASE);
}

void KBDInitialise(void) { }
void KBDSync(void) { NEOWait(); }                                                   // (Only while it is waiting for something)
void SNDInitialise(void) { }
int SNDGetSampleFrequency(void) { return 31623; }                                   // neo_sound.c
uint8_t GMPGetControllerCount(void) { return KEYGetJoysticks(); }
uint32_t GMPReadDigitalController(uint8_t index) { return KEYGetJoystick(index); }

/**
 * @brief      The debugging output : a line at a time in the log.
 */
void FDBWrite(uint8_t c) {
    static char line[81];
    static unsigned n = 0;
    if (c >= ' ' && c < 0x7F) line[n++] = c;
    if ((c != 13 && c != 10 && n < sizeof(line) - 1) || n == 0) return;
    line[n] = '\0';n = 0;
    COMWrite(line);COMWrite((char *)"\n");
}

//
//      The serial port, and the UEXT's other pins (neo_pins.c).
//
static int received = -1;
bool SERInitialise(void) { return true; }
void SERCheckDataAvailable(void) { CONWriteString("Use control.py.\r"); }          // The link that nxmit uses is left out.
void SERSetSerialFormat(uint32_t baudRate,uint32_t protocol) { PINSetSerial(baudRate); }
bool SERIsByteAvailable(void) {
    if (received < 0) received = COMUartRead();
    if (received < 0) NEOWait();
    return received >= 0;
}
uint8_t SERReadByte(void) { const uint8_t c = received;received = -1;return c; }
void SERWriteByte(uint8_t b) { for (int i = 0;i < 100 && !COMUartWrite(b);i++) COMWait(1); }

//
//      0 is good, and 1 bad.
//
int UEXTSetGPIODirection(int gpio,int pinType) {
    return PINSetDirection(gpio,(pinType == UEXT_OUTPUT) ? PIN_OUTPUT : (pinType == UEXT_ANALOGUE) ? PIN_ANALOGUE : PIN_INPUT) ? 0 : 1;
}
int UEXTSetGPIO(int gpio,bool isOn) { return PINWrite(gpio,isOn) ? 0 : 1; }
int UEXTGetGPIO(int gpio,bool *pIsHigh) { *pIsHigh = PINRead(gpio);return 0; }
int UEXTGetGPIOAnalogue(int gpio,uint16_t *pLevel) { *pLevel = PINReadAnalogue(gpio);return 0; }
int UEXTI2CInitialise(void) { return 0; }                                           // (When it is first used)
int UEXTI2CReadBlock(uint8_t device,uint8_t *data,size_t size) { return PINReadI2C(device,data,size) ? 0 : 1; }
int UEXTI2CWriteBlock(uint8_t device,uint8_t *data,size_t size) { return PINWriteI2C(device,data,size) ? 0 : 1; }
int UEXTSPIInitialise(void) { return 0; }
int UEXTSPIReadBlock(uint8_t *data,size_t size) { return PINReadSPI(data,size) ? 0 : 1; }
int UEXTSPIWriteBlock(uint8_t *data,size_t size) { return PINWriteSPI(data,size) ? 0 : 1; }

// *******************************************************************************************
//
//                                          Files
//
// *******************************************************************************************

#ifdef RUNTIME
#define ROOT            ""
#else
#define ROOT            "/neo6502"                                                  // The rest of the card is for other things.
#endif
#define COPY_SIZE       (16384)

static int32_t handles[FIO_NUM_FILES] = { -1,-1,-1,-1,-1,-1,-1,-1 };
static int32_t listing = -1;

void STOInitialise(void) { }
void STOSynchronise(void) { if (ROOT[0] != '\0' && STGIsAvailable()) { char root[] = ROOT "/";root[sizeof(root) - 2] = '\0';FSCreateDirectory(root); } }

/**
 * @brief      A name, from the root of the Neo's files : "" is that, or "/games/chess.neo".
 */
static std::string _Absolute(const std::string& name) {
    std::string path = (!name.empty() && name[0] == '/') ? "" : current;
    size_t at = 0;
    while (at < name.size()) {
        size_t end = name.find('/',at);
        if (end == std::string::npos) end = name.size();
        const std::string part = name.substr(at,end - at);
        at = end + 1;
        if (part == "..") { const size_t slash = path.rfind('/');path = (slash == std::string::npos) ? "" : path.substr(0,slash); }
        else if (part != "" && part != ".") path += "/" + part;
    }
    return path;
}

//
//      The storage takes a name in a buffer of its own.
//
struct NAME {
    char text[FS_MAXFILENAMESIZE+1];
    bool isGood;
    NAME(const std::string& name) {
        std::string path = ROOT + _Absolute(name);
        if (path.empty()) path = "/";
        isGood = path.size() <= FS_MAXFILENAMESIZE;
        snprintf(text,sizeof(text),"%s",path.c_str());
    }
};

static uint8_t _Error(int32_t e) {
    if (e >= 0) return FIOERROR_OK;
    switch (e) {
        case FSERR_BADNAME:     return FIOERROR_INVALID_NAME;
        case FSERR_EXIST:       return FIOERROR_NO_FILE;
        case FSERR_PROTECTED:   return FIOERROR_WRITE_PROTECTED;
        case FSERR_BADHANDLE:   case FSERR_TYPE : return FIOERROR_INVALID_PARAMETER;
        case FSERR_EOF:         return FIOERROR_EOF;
        case FSERR_STORAGE:     return FIOERROR_NOT_READY;
        case FSERR_FOUND:       return FIOERROR_EXIST;
        case FSERR_DENIED:      return FIOERROR_DENIED;
        case FSERR_TOOMANY:     return FIOERROR_TOO_MANY_OPEN_FILES;
        default:                return FIOERROR_DISK_ERR;
    }
}

static uint8_t _Attributes(const FSOBJECTINFO *info) {
    return (info->isDirectory ? FIOATTR_DIR : 0) | (info->isHidden ? FIOATTR_HIDDEN : 0) | (info->isProtected ? FIOATTR_READONLY : 0);
}

#define CHECK(name)     { if (!(name).isGood) return FIOERROR_INVALID_NAME; if (!STGIsAvailable()) return FIOERROR_NOT_READY; }

uint8_t FISRenameFile(const std::string& oldFilename,const std::string& newFilename) {
    NAME from(oldFilename),to(newFilename);
    CHECK(from);CHECK(to);
    return _Error(FSRename(from.text,to.text));
}

uint8_t FISCopyFile(const std::string& oldFilename,const std::string& newFilename) {
    NAME from(oldFilename),to(newFilename);
    CHECK(from);CHECK(to);
    if (strcasecmp(from.text,to.text) == 0) return FIOERROR_DENIED;
    const int32_t in = FSOpenMode(from.text,FSMODE_READ);
    if (in < 0) return _Error(in);
    const int32_t out = FSOpenMode(to.text,FSMODE_WRITE | FSMODE_CREATE);
    if (out < 0) { FSClose(in);return _Error(out); }
    uint8_t *buffer = (uint8_t *)malloc(COPY_SIZE);
    int32_t n = (buffer == NULL) ? FSERR_SYSTEM : 0;
    while (buffer != NULL && (n = FSRead(in,buffer,COPY_SIZE)) > 0) if (FSWrite(out,buffer,n) != n) { n = FSERR_DENIED;break; } // (It is full.)
    free(buffer);
    FSClose(in);
    const int32_t closed = FSClose(out);
    return _Error((n < 0 && n != FSERR_EOF) ? n : closed);
}

uint8_t FISDeleteFile(const std::string& filename) {
    NAME name(filename);
    CHECK(name);
    if (_Absolute(filename).empty()) return FIOERROR_DENIED;                        // (All of it)
    return _Error(FSRemove(name.text));
}

uint8_t FISCreateDirectory(const std::string& filename) {
    NAME name(filename);
    CHECK(name);
    return _Error(FSCreateDirectory(name.text));
}

uint8_t FISStatFile(const std::string& filename,uint32_t *length,uint8_t *attribs) {
    NAME name(filename);
    FSOBJECTINFO info;
    *length = 0;*attribs = 0;
    CHECK(name);
    if (_Absolute(filename).empty()) { *attribs = FIOATTR_DIR;return FIOERROR_OK; }
    const int32_t e = FSStatus(name.text,&info);
    if (e < 0) return _Error(e);
    *length = info.isDirectory ? 0 : info.size;*attribs = _Attributes(&info);
    return FIOERROR_OK;
}

uint8_t FISChangeDirectory(const std::string& filename) {
    uint32_t size;
    uint8_t attribs;
    const uint8_t e = FISStatFile(filename,&size,&attribs);
    if (e != FIOERROR_OK) return (e == FIOERROR_NO_FILE) ? (uint8_t)FIOERROR_NO_PATH : e;
    if (!(attribs & FIOATTR_DIR)) return FIOERROR_NO_PATH;
    current = _Absolute(filename);
    return FIOERROR_OK;
}

void FWSetDirectory(const char *name) {
    std::string path(name);
    if (path.compare(0,strlen(ROOT),ROOT) == 0) path = path.substr(strlen(ROOT));
    const size_t slash = path.rfind('/');
    FISChangeDirectory("/" + ((slash == std::string::npos) ? std::string() : path.substr(0,slash)));
}

uint8_t FISGetCurrentDirectory(char *target,int maxSize) {
    if (maxSize <= 0) return FIOERROR_INVALID_PARAMETER;
    snprintf(target,maxSize,"%s",current.empty() ? "/" : current.c_str());
    return FIOERROR_OK;
}

uint8_t FISSetFileAttributes(const std::string& filename,uint8_t attribs) {
    NAME name(filename);
    CHECK(name);
    return _Error(FSProtect(name.text,(attribs & FIOATTR_READONLY) != 0));
}

uint8_t FISCloseDir() {
    if (listing >= 0) FSCloseDirectory(listing);
    listing = -1;
    return FIOERROR_OK;
}

uint8_t FISOpenDir(const std::string& filename) {
    NAME name(filename);
    CHECK(name);
    FISCloseDir();
    listing = FSOpenDirectory(name.text);
    return _Error(listing);
}

uint8_t FISReadDir(std::string& filename,uint32_t *size,uint8_t *attribs) {
    if (listing < 0) return FIOERROR_UNKNOWN;
    FSOBJECTINFO info;
    int32_t e;
    do e = FSReadDirectory(listing,&info); while (e == FSERR_BADNAME || (e == 0 && (strcmp(info.name,".") == 0 || strcmp(info.name,"..") == 0)));
    if (e < 0) { FISCloseDir();return _Error(e); }
    filename = info.name;*size = info.isDirectory ? 0 : info.size;*attribs = _Attributes(&info);
    return FIOERROR_OK;
}

uint8_t FISOpenFileHandle(uint8_t fileno,const std::string& filename,uint8_t mode) {
    static const int modes[] = { FSMODE_READ,FSMODE_WRITE,FSMODE_READ | FSMODE_WRITE,FSMODE_READ | FSMODE_WRITE | FSMODE_CREATE };
    if (fileno >= FIO_NUM_FILES || mode >= 4 || handles[fileno] >= 0) return FIOERROR_INVALID_PARAMETER;
    NAME name(filename);
    CHECK(name);
    handles[fileno] = FSOpenMode(name.text,modes[mode]);
    return _Error(handles[fileno]);
}

uint8_t FISCloseFileHandle(uint8_t fileno) {
    if (fileno == 0xFF) {
        for (int i = 0;i < FIO_NUM_FILES;i++) if (handles[i] >= 0) FISCloseFileHandle(i);
        return FIOERROR_OK;
    }
    if (fileno >= FIO_NUM_FILES || handles[fileno] < 0) return FIOERROR_INVALID_PARAMETER;
    const int32_t e = FSClose(handles[fileno]);
    handles[fileno] = -1;
    return _Error(e);
}

#define HANDLE(n)       (((n) < FIO_NUM_FILES) ? handles[n] : -1)
#define CHECKHANDLE(n)  { if (HANDLE(n) < 0) return FIOERROR_INVALID_PARAMETER; }

uint8_t FISSeekFileHandle(uint8_t fileno,uint32_t offset) {
    CHECKHANDLE(fileno);
    return _Error(FSSeek(handles[fileno],offset));
}

uint8_t FISTellFileHandle(uint8_t fileno,uint32_t *offset) {
    CHECKHANDLE(fileno);
    const int32_t n = FSTell(handles[fileno]);
    if (n >= 0) *offset = n;
    return _Error(n);
}

uint8_t FISReadFileHandle(uint8_t fileno,uint16_t address,uint16_t *size) {
    CHECKHANDLE(fileno);
    uint8_t *to = (address == 0xFFFF) ? gfxObjectMemory : cpuMemory + address;      // $FFFF is the graphics memory.
    const int most = (address == 0xFFFF) ? GFX_MEMORY_SIZE : MEMORY_SIZE - address;
    const int32_t n = FSRead(handles[fileno],to,(*size < most) ? *size : most);
    *size = (n < 0) ? 0 : n;
    return (n == FSERR_EOF) ? (uint8_t)FIOERROR_OK : _Error(n);
}

uint8_t FISWriteFileHandle(uint8_t fileno,uint16_t address,uint16_t *size) {
    CHECKHANDLE(fileno);
    const int most = MEMORY_SIZE - address;
    const int32_t n = FSWrite(handles[fileno],cpuMemory + address,(*size < most) ? *size : most);
    *size = (n < 0) ? 0 : n;
    return _Error(n);
}

uint8_t FISGetSizeFileHandle(uint8_t fileno,uint32_t *size) {
    CHECKHANDLE(fileno);
    const int32_t n = FSSize(handles[fileno]);
    if (n >= 0) *size = n;
    return _Error(n);
}

uint8_t FISSetSizeFileHandle(uint8_t fileno,uint32_t size) {
    CHECKHANDLE(fileno);
    return _Error(FSSetSize(handles[fileno],size));
}
