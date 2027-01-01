// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control.c
//      Purpose :   Control of the Neo from the PC, over the serial link.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A program on the PC (source/scripts/control.py) sends commands over the serial
//      link : on the board the USB-C port the log uses, in the runtime a TCP port (-control).
//      They are done by CTLUpdate(), between the machine's frames.
//
//      A command is a line of text : a word, then its arguments, separated by spaces. Every
//      number, and every name or data, is in hex (names and data as two digits a byte), so
//      nothing needs quoting. The reply is a line : "OK", perhaps followed by a space and
//      the answer, or "ERR" and a message.
//
//      HELLO                       Start : the log is turned off. OK NEOCONTROL <version>
//      BYE                         End : the log is turned on again (also after 10s silence).
//      STATUS                      OK <paused> <frames left to run> <frame count>
//      DIR <dir>                   OK <entries> : each <D or F>:<size>:<name>, comma separated
//      READ <file> <offset> <n>    OK <data> : up to n bytes (n up to 4096) from offset
//      WRITE <file> <offset> <data>   Write into an existing file (extending it at its end)
//      ZERO <file> <offset> <n>    Write zeros, as WRITE
//      CREATE <file>               A new empty file (replacing any)
//      DELETE <file>               Delete a file, or an empty directory
//      RENAME <old> <new>
//      MKDIR <dir>
//      REGS                        OK <a> <x> <y> <s> <p> <pc>
//      SETREG <reg> <value>        A X Y S P PC
//      PEEK <address> <n>          OK <data> : up to 4096 bytes
//      POKE <address> <data>
//      RESET                       Turn it off and on
//      LOAD <file>                 Turn it off and on, and run a program
//      TYPE <text>                 Type it
//      JOYSTICK <n> <bits>         Hold a gamepad, 0 to 3 : 1 left, 2 right, 4 up, 8 down, 10 A, 20 B, 40 X, 80 Y
//      MOUSE <dx> <dy> [<buttons>] Move it, by 16 bits each : 1 left, 2 right, 4 middle
//      PAUSE, RESUME               Stop and start it
//      RUN <frames>                Run that many frames, then pause
//      TURBO [<n>]                 OK <n> : the CPU's, 0 or 1
//      SPEED [n]                   OK <n> : times real speed, 0 flat out
//      KEYS <modifiers> [codes]    Hold these USB keys (hex pairs, 6 at most), until the next KEYS
//      NETWORK [<in>]              OK <state> <address> : 0 off, 1 broken, 2 no cable, 3 no address,
//                                  4 ready. <in> 0 pretends that the cable is out, 1 in
//      REPORT <type> <id> <data>   Pretend that a USB device sent this : D (its descriptor), G
//                                  (a pad), U (unplugged) or M (mouse). id is its VID and PID
//      STATS                       OK <us> <cycles> <us busy> <frames> <drawn> <free memory>
//      SOUND                       OK <data> : the last 10ms played, 16 bit samples, left, right
//      TASKS                       OK <name>:<core>:<us>, ... since the last TASKS (the board)
//      LINE <y>                    OK <count><colour>... : a line of the display (720), count 3
//                                  digits, colour 6 (red, green, blue) ; or = as the one above
//

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stddef.h>
#include "control_module.h"
#include "hid_module.h"
#include "hid_module_local.h"
#include "neo_module.h"
#include "cpu65c02.h"
#include "network_module.h"
#include "keyboard_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "display_module.h"

#define VERSION         (1)
#define MAX_REPORT      (512)                                                       // and a USB report
#define MAX_DATA        (4096)                                                      // Bytes a command or reply carries
#define LINE_SIZE       (DSP_WIDTH * 9 + 64)                                        // (A LINE, with every pixel different)
#define TIMEOUT_MS      (10000)                                                     // Silence : the log comes back.
#define TIME_SLICE_MS   (20)                                                        // Longest CTLUpdate() runs for

static char *command = NULL;                                                        // The line coming in
static int commandLength = 0;
static char *reply;                                                                 // The line going out
static uint8_t *data;                                                               // (These are malloced : in PSRAM on the board.)
static bool connected = false;
static uint32_t lastCommand;

// *******************************************************************************************
//
//                                      Arguments
//
// *******************************************************************************************

static char *arguments[4];
static int argumentCount;

#define CTL_OWN_CTLSetWaiting
#define CTL_OWN_IsForFiles
#define CTL_NO_IsForFiles
#include "control_shared.h"

// *******************************************************************************************
//
//                                      The machine's commands
//
// *******************************************************************************************

static const struct { const char *name;int size,offset; } registers[] = {
    #define REGISTER(name,part) { name,sizeof(((C02STATE *)0)->part),offsetof(C02STATE,part) }
    REGISTER("A",a),REGISTER("X",x),REGISTER("Y",y),REGISTER("S",s),REGISTER("P",p),REGISTER("PC",pc)
};
#define REGISTERS   ((int)(sizeof(registers) / sizeof(registers[0])))

static void _Registers(void) {
    const uint8_t *cpu = (const uint8_t *)&c02;
    _Reply("OK");
    for (int i = 0;i < REGISTERS;i++) {
        const uint8_t *p = cpu + registers[i].offset;
        if (registers[i].size == 1) _AddText(" %02X",*p); else _AddText(" %04X",*(const uint16_t *)p);
    }
}

static void _SetRegister(void) {
    uint32_t value;
    if (argumentCount < 3 || !_Number(2,&value)) { _Error("arguments",0);return; }
    for (char *p = arguments[1];*p != '\0';p++) *p = toupper(*p);
    for (int i = 0;i < REGISTERS;i++) if (strcmp(arguments[1],registers[i].name) == 0) {
        uint8_t *p = (uint8_t *)&c02 + registers[i].offset;
        if (registers[i].size == 1) *p = value; else *(uint16_t *)p = value;
        _Reply("OK");
        return;
    }
    _Error("register",0);
}

static void _Peek(void) {
    uint32_t address,count;
    if (!_Number(1,&address) || !_Number(2,&count) || count > MAX_DATA) { _Error("arguments",0);return; }
    for (uint32_t i = 0;i < count;i++) data[i] = cpuMemory[(address + i) & 0xFFFF];
    _Reply("OK ");
    _AddHex(data,count);
}

static void _Poke(void) {
    uint32_t address;
    int count = _Bytes(2,data,MAX_DATA);
    if (!_Number(1,&address) || count < 0) { _Error("arguments",0);return; }
    for (int i = 0;i < count;i++) cpuMemory[(address + i) & 0xFFFF] = data[i];
    _Reply("OK");
}

/**
 * @brief      MOUSE dx dy buttons : as if it had moved. dx and dy are 16 bits, signed.
 */
static void _Mouse(void) {
    uint32_t x = 0,y = 0,b = 0;
    if (!_Number(1,&x) || !_Number(2,&y)) { _Error("arguments",0);return; }
    _Number(3,&b);
    uint8_t report[9] = { x,x >> 8,y,y >> 8,0,0,b & 1,(b >> 1) & 1,(b >> 2) & 1 };
    USBREPORT r = { .type = 'M',.data = report,.length = sizeof(report) };
    HIDProcessMouseReport(&r);
    _Reply("OK");
}

static void _Joystick(void) {
    uint32_t n,bits;
    if (!_Number(1,&n) || !_Number(2,&bits) || n > 3 || bits > 0xFF) { _Error("arguments",0);return; }
    KEYHoldJoystick(n,bits);
    _Reply("OK");
}

static void _Load(void) {
    char name[FS_MAXFILENAMESIZE+1];
    if (!_Name(1,name) || !NEOLoad(name)) { _Error("load",0);return; }
    _Reply("OK");
}

static void _Type(void) {
    int count = _Bytes(1,data,MAX_DATA - 1);
    if (count < 0) { _Error("arguments",0);return; }
    data[count] = '\0';
    KEYType((char *)data);
    _Reply("OK");
}

static void _Turbo(void) {
    uint32_t n;
    if (_Number(1,&n)) NEOSetTurbo(n != 0);
    _Reply("OK");_AddText(" %X",NEOGetTurbo());
}

static void _Speed(void) {
    uint32_t n;
    if (argumentCount > 1) {
        if (!_Number(1,&n) || n > NEO_MAX_SPEED) { _Error("arguments",0);return; }
        NEOSetSpeed(n);
    }
    _Reply("OK");_AddText(" %X",NEOGetSpeed());
}

static void _Run(void) {
    uint32_t frames;
    if (!_Number(1,&frames)) { _Error("arguments",0);return; }
    NEORunFrames(frames);
    NEODrawNextFrame();                                                            // (So a picture is of now.)
    _Reply("OK");
}

static void _Statistics(void) {
    const NEOSTATISTICS *s = NEOGetStatistics();
    snprintf(reply,LINE_SIZE,"OK %llX %llX %llX %X %X %X",(unsigned long long)COMClockMicroseconds(),
             (unsigned long long)s->cycles,(unsigned long long)s->busy,(unsigned)s->frames,(unsigned)s->drawn,
             (unsigned)COMGetFreeSystemMemory());
}

// *******************************************************************************************
//
//                                      Commands
//
// *******************************************************************************************

static void _Execute(void) {
    argumentCount = 0;                                                              // Split into words.
    char *p = command;
    while (*p != '\0' && argumentCount < 4) {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        arguments[argumentCount++] = p;
        while (*p != ' ' && *p != '\0') p++;
        if (*p == ' ') *p++ = '\0';
    }
    if (argumentCount == 0) return;                                                 // (Blank : no reply.)
    char *word = arguments[0];
    for (char *q = word;*q != '\0';q++) *q = toupper(*q);
    if (strcmp(word,"HELLO") == 0) {
        connected = true;COMSetLogging(false);
        snprintf(reply,LINE_SIZE,"OK NEOCONTROL %d",VERSION);
    } else if (!connected) {                                                        // Anything else first : ignored.
        return;
    } else if (strcmp(word,"BYE") == 0) { _Reply("OK"); }
    else if (strcmp(word,"STATUS") == 0) { _Reply("OK");_AddText(" %d",NEOIsPaused());_AddText(" %X",NEOFramesLeft());_AddText(" %X",NEOGetStatistics()->frames); }
    else if (strcmp(word,"REGS") == 0) _Registers();
    else if (strcmp(word,"SETREG") == 0) _SetRegister();
    else if (strcmp(word,"PEEK") == 0) _Peek();
    else if (strcmp(word,"POKE") == 0) _Poke();
    else if (strcmp(word,"TYPE") == 0) _Type();
    else if (strcmp(word,"JOYSTICK") == 0) _Joystick();
    else if (strcmp(word,"MOUSE") == 0) _Mouse();
    else if (strcmp(word,"LOAD") == 0) _Load();
    else if (strcmp(word,"RESET") == 0) { NEOReset();_Reply("OK"); }
    else if (strcmp(word,"PAUSE") == 0) { NEOPause(true);NEODrawNextFrame();_Reply("OK"); }
    else if (strcmp(word,"RESUME") == 0) { NEOPause(false);_Reply("OK"); }
    else if (strcmp(word,"RUN") == 0) _Run();
    else if (strcmp(word,"SPEED") == 0) _Speed();
    else if (strcmp(word,"TURBO") == 0) _Turbo();
    else if (strcmp(word,"STATS") == 0) _Statistics();
    else if (_SharedCommand(word)) { }
    else _Error("unknown command",0);
    strcat(reply,"\n");
    COMSerialWriteBlock((const uint8_t *)reply,strlen(reply));
    if (strcmp(word,"BYE") == 0) { connected = false;COMSetLogging(true); }
}

/**
 * @brief      Do any commands that have come in, for up to 20ms.
 */
void CTLUpdate(void) {
    uint32_t start = COMClock();
    int c;
    if (command == NULL) {
        char *lines = malloc(LINE_SIZE * 2 + MAX_DATA);
        if (lines == NULL) return;
        command = lines;reply = lines + LINE_SIZE;data = (uint8_t *)(lines + LINE_SIZE * 2);
    }
    while (COMClock() - start < TIME_SLICE_MS && (c = COMSerialRead()) >= 0) {
        if (c == '\n' || c == '\r') {
            command[commandLength] = '\0';
            if (commandLength > 0) {
                _Execute();
                lastCommand = COMClock();                                           // (Afterwards, as some take a while.)
            }
            commandLength = 0;
        } else if (commandLength < LINE_SIZE - 1) {
            command[commandLength++] = c;
        }
    }
    if (connected && COMClock() - lastCommand > TIMEOUT_MS) {                       // Gone quiet : the log back.
        connected = false;COMSetLogging(true);
    }
}
