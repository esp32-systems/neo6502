// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_module.h
//      Purpose :   The Neo6502 : a 65C02, and the firmware's API
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NEO_CLOCK       (6250000)                                                   // The 65C02's, Hz
#define NEO_FRAMES      (60)                                                        // A second
#define NEO_FRAME       (NEO_CLOCK / NEO_FRAMES)                                    // Cycles
#define NEO_FRAME_US    (1000000 / NEO_FRAMES)
#define NEO_MAX_SPEED   (16)
#define NEO_API         (0xFF00)                                                    // Writing here does what is asked in the bytes after it.
#define NEO_WIDTH       (320)
#define NEO_HEIGHT      (240)
#define NEO_LOCALES     (8)

#ifndef __cplusplus
extern uint8_t cpuMemory[];                                                         // The firmware's : all 64K, and the picture
extern uint8_t graphicsMemory[];
#endif

typedef struct {
    uint64_t cycles,busy;                                                           // The CPU's, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} NEOSTATISTICS;

//      neo_machine.c
bool NEOInitialise(void);                                                           // false if there isn't enough memory
void NEOReset(void);                                                                // Turn it off, and on
bool NEOLoad(const char *name);                                                     // Then run a program, on the storage
bool NEOLoadData(const uint8_t *data,int size);                                     // or one that has been read
void NEOSetTurbo(bool on);                                                          // The CPU has all the time there is
bool NEOGetTurbo(void);
void NEOAdjustTurbo(int taken,int most);                                            // After a frame, microseconds
void NEORunFrame(bool draw);
int64_t NEOClock(void);                                                             // Cycles since the start, but for turbo's
void NEOWait(void);                                                                 // The firmware is waiting : a millisecond goes by.
void NEOAskReset(void);                                                             // From the firmware : after this instruction
bool NEOWantsReset(void);                                                           // It did.
#ifdef CPU_DEBUGGER
void NEOSetIdle(void (*idle)(void));                                                // Tell the debugger about it, and what to call while it is stopped
#endif
//      neo_run.c
bool NEOUpdate(void);                                                               // Run a frame, if it is time for one
void NEOSetSpeed(int times);                                                        // 0 is flat out
int NEOGetSpeed(void);
void NEOPause(bool on);
bool NEOIsPaused(void);
void NEORunFrames(uint32_t frames);                                                 // Then pause
uint32_t NEOFramesLeft(void);
void NEODrawNextFrame(void);
NEOSTATISTICS *NEOGetStatistics(void);
//      neo_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDFrame(void);                                                                // Draw what there is
//      neo_sound.c
bool AUDInitialise(int sampleRate);
void AUDFill(int16_t *stereo,int frames);
//      neo_keyboard.c
void KEYEvent(uint8_t code,uint8_t modifiers,bool isDown);                          // From the keyboard's task
void KEYUpdate(void);                                                               // Gives them to the firmware
void KEYType(const char *text);
bool KEYIsTyping(void);
void KEYHoldJoystick(int n,uint8_t bits);                                           // JOY_xxx
void KEYSetJoystick(int n,uint8_t bits);
uint8_t KEYGetJoystick(int n);
void KEYSetJoysticks(int count);                                                    // How many are there
int KEYGetJoysticks(void);
enum { JOY_LEFT = 1,JOY_RIGHT = 2,JOY_UP = 4,JOY_DOWN = 8,JOY_A = 16,JOY_B = 32,JOY_X = 64,JOY_Y = 128 };
//      neo_pins.c : UEXT's, by the Neo6502's GPIO numbers. What there isn't fails.
typedef enum { PIN_INPUT,PIN_OUTPUT,PIN_ANALOGUE } PINTYPE;
bool PINSetDirection(int gpio,PINTYPE type);
bool PINWrite(int gpio,bool isHigh);
bool PINRead(int gpio);
int PINReadAnalogue(int gpio);                                                      // 0 to 4095, for 3.3V
bool PINReadI2C(uint8_t device,uint8_t *data,int size);
bool PINWriteI2C(uint8_t device,const uint8_t *data,int size);
bool PINReadSPI(uint8_t *data,int size);
bool PINWriteSPI(const uint8_t *data,int size);
void PINSetSerial(int baud);
//      neo_firmware.cpp : what the firmware's C++ is asked to do
void FWReset(void);
void FWCommand(void);                                                               // What is at NEO_API
void FWTick(void);                                                                  // 50 times a second
void FWFrame(void);                                                                 // Each frame
void FWKey(bool isDown,uint8_t code,uint8_t modifiers);
bool FWWantsKey(void);                                                              // The program has taken the last one.
void FWType(uint8_t c);
void FWMouse(int dx,int dy,int buttons,int wheel);
const uint32_t *FWPalette(uint32_t *version);                                       // It changes when they do.
const uint8_t *FWCursor(int *x,int *y);                                             // 16 x 16, $FF is clear. NULL : none
int FWSample(void);                                                                 // The next, -127 to 127
void FWSetLocale(int n);                                                            // The keyboard's country, from the next reset
int FWGetLocale(void);
const char *FWLocaleName(int n);
bool FWLoad(const uint8_t *data,int size);
void FWSetDirectory(const char *name);                                              // The one that a file is in, on the storage

#ifdef __cplusplus
}
#endif
