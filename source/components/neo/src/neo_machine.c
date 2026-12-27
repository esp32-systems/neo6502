// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_machine.c
//      Purpose :   The 65C02, its time, and running a frame
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is a 65C02 and 64K of RAM. There is nothing else for the CPU to see but the API : a write to $FF00 has the firmware
//      do what is asked in the bytes after it, there and then. The CPU has no time go by while it is done.
//
//      The firmware's clock is the CPU's cycles, so that everything stays in step when it is faster, or stopped.
//

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "common_module.h"
#include "storage_module.h"
#include "neo_module.h"
#include "cpu65c02.h"
#ifdef CPU_DEBUGGER
#include "c02_debugger.h"
#endif

#define TICK            (NEO_CLOCK / 50)                                            // The firmware's, for sound
#define PIECE           (NEO_FRAME / 32 + 1)
#define TURBO_MOST      (24)
#define MOST_PROGRAM    (256 * 1024)

static int64_t now = 0,nextTick = 0;                                                // Cycles, but for turbo's
static int overrun = 0;                                                             // Cycles that were run too many
static int rate = 1,turboRate = 1;
static bool turbo = false,resetWanted = false;

static inline __attribute__((always_inline)) void _Write(uint16_t a,uint8_t d) {
    cpuMemory[a] = d;
    if (__builtin_expect(a == NEO_API,0)) FWCommand();
}

#define C02_READ(a)             (cpuMemory[a])
#define C02_WRITE(a,d)          _Write(a,d)
#include "c02_execute.h"

#ifdef CPU_DEBUGGER
#define EXECUTE(n)      DBGExecute(n)
static uint8_t _Peek(uint16_t address) { return cpuMemory[address]; }
static void _DebuggerLines(int line,char *buffer) {
    const uint8_t *api = cpuMemory + NEO_API;
    if (line == 1) sprintf(buffer,"API\t%02X:%02X",api[0],api[1]);
    if (line == 3) sprintf(buffer,"ERR\t%02X",api[2]);
    if (line == 4) sprintf(buffer,"PAR\t%02X %02X %02X %02X",api[4],api[5],api[6],api[7]);
    if (line == 5) sprintf(buffer,"\t%02X %02X %02X %02X",api[8],api[9],api[10],api[11]);
}
void NEOSetIdle(void (*idle)(void)) { DBGSetMachine(_Peek,_DebuggerLines,NEOReset);DBGSetIdle(idle); }
#else
#define EXECUTE(n)      C02Execute(n)
#endif

int64_t NEOClock(void) { return now; }
void NEOSetTurbo(bool on) { turbo = on;turboRate = 1; }
bool NEOGetTurbo(void) { return turbo; }
void NEOAskReset(void) { resetWanted = true;C02StopExecution(); }
bool NEOWantsReset(void) { const bool r = resetWanted;resetWanted = false;return r; }

/**
 * @brief      Turbo's rate is changed a little after each frame, to use the time there is.
 */
void NEOAdjustTurbo(int taken,int most) {
    if (!turbo) return;
    if (taken > most) turboRate = (turboRate * most / taken < 1) ? 1 : turboRate * most / taken;
    else if (turboRate < TURBO_MOST && taken * (turboRate + 1) / turboRate < most) turboRate++;
}

/**
 * @brief      The firmware is waiting for something, in the middle of an instruction. Its clock has to go on.
 */
void NEOWait(void) {
    COMUpdate();
    COMWait(1);
    now += NEO_CLOCK / 1000;
    KEYUpdate();
}

static void _ResetCPU(void) {
    C02Reset();
    overrun = 0;
    #ifdef CPU_DEBUGGER
    DBGAfterReset();
    #endif
}

void NEOReset(void) {
    FWReset();
    _ResetCPU();
}

bool NEOLoadData(const uint8_t *data,int size) {
    NEOReset();
    if (!FWLoad(data,size)) return false;
    _ResetCPU();                                                                    // From where it said
    return true;
}

bool NEOLoad(const char *name) {
    char file[FS_MAXFILENAMESIZE+1];
    snprintf(file,sizeof(file),"%s",name);
    int32_t h = STGIsAvailable() ? FSOpenMode(file,FSMODE_READ) : -1;
    if (h < 0) return false;
    uint8_t *data = malloc(MOST_PROGRAM);
    const int size = (data == NULL) ? -1 : FSRead(h,data,MOST_PROGRAM);
    FSClose(h);
    const bool isIn = size > 0 && NEOLoadData(data,size);
    free(data);
    if (isIn) FWSetDirectory(name);
    return isIn;
}

bool NEOInitialise(void) {
    if (!VIDInitialise()) return false;
    FWReset();
    return true;
}

void KEEPINRAM(NEORunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    static int part = 0;                                                            // A frame isn't a whole number of cycles.
    rate = turbo ? turboRate : 1;
    KEYUpdate();
    part += NEO_CLOCK % NEO_FRAMES;
    int left = NEO_FRAME + part / NEO_FRAMES;
    part %= NEO_FRAMES;
    NEOGetStatistics()->cycles += (int64_t)left * rate;
    while (left > 0) {
        const int n = (left < PIECE) ? left : PIECE,wanted = n * rate - overrun;
        overrun = (wanted > 0) ? EXECUTE(wanted) - wanted : -wanted;
        if (overrun < 0) overrun = 0;                                               // (It was stopped.)
        now += n;left -= n;
        if (now >= nextTick) { FWTick();nextTick = (now - nextTick > TICK * 4) ? now + TICK : nextTick + TICK; }
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) break;
        #endif
        if (resetWanted) break;
    }
    if (draw) VIDFrame();
    FWFrame();
}
