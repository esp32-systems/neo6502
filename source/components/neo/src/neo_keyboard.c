// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_keyboard.c
//      Purpose :   Keys, typing by itself, and gamepads
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The firmware takes a USB keyboard's codes. They come from the keyboard's task, and are queued so that it has them between
//      its frames.
//

#include <string.h>
#include "common_module.h"
#include "neo_module.h"
#include "hid_module.h"
#include "usb_keycodes.h"

#define EVENTS          (64)                                                        // A power of 2
typedef struct { uint8_t code,modifiers;bool isDown; } EVENT;

static EVENT events[EVENTS];
static uint32_t in = 0,out = 0;

void KEYEvent(uint8_t code,uint8_t modifiers,bool isDown) {
    if (in - __atomic_load_n(&out,__ATOMIC_ACQUIRE) >= EVENTS) return;
    if (code >= KEY_KP1 && code <= KEY_KP0) code = code - KEY_KP1 + KEY_1;          // The number pad is the numbers.
    if (code == KEY_KPENTER) code = KEY_ENTER;
    events[in % EVENTS] = (EVENT){ code,modifiers,isDown };
    __atomic_store_n(&in,in + 1,__ATOMIC_RELEASE);
}

static char typing[4096];
static int typeAt = -1;                                                             // -1 : not typing

void KEYType(const char *text) {
    if (typeAt < 0) { typing[0] = '\0';typeAt = 0; }                                // Or else it goes after what is being typed.
    if (typeAt > 0) { memmove(typing,typing + typeAt,strlen(typing + typeAt) + 1);typeAt = 0; }
    strncat(typing,text,sizeof(typing) - 1 - strlen(typing));
}
bool KEYIsTyping(void) { return typeAt >= 0; }

static void _Mouse(void) {
    static int32_t wasX = 0,wasY = 0,wasWheel = 0;
    int32_t x,y,buttons;
    if (!HIDGetMouseMovement(&x,&y)) return;
    HIDGetMouseStatus(NULL,NULL,&buttons);
    const int32_t wheel = HIDGetMouseWheel();
    FWMouse(x - wasX,y - wasY,buttons,wheel - wasWheel);
    wasX = x;wasY = y;wasWheel = wheel;
}

void KEYUpdate(void) {
    while (out != __atomic_load_n(&in,__ATOMIC_ACQUIRE)) {
        const EVENT e = events[out % EVENTS];
        __atomic_store_n(&out,out + 1,__ATOMIC_RELEASE);
        FWKey(e.isDown,e.code,e.modifiers);
    }
    _Mouse();
    if (typeAt < 0 || !FWWantsKey()) return;
    const char c = typing[typeAt];
    if (c == '\0') { typeAt = -1;return; }
    typeAt++;
    FWType((c == '\n') ? 13 : c);
}

static uint8_t pads[HID_MAX_GAMEPADS],held[HID_MAX_GAMEPADS];
static int count = 0;

void KEYSetJoystick(int n,uint8_t bits) { pads[n] = bits; }
void KEYHoldJoystick(int n,uint8_t bits) { held[n] = bits;if (n >= count) count = n + 1; }
uint8_t KEYGetJoystick(int n) { return (n < 0 || n >= HID_MAX_GAMEPADS) ? 0 : pads[n] | held[n]; }
void KEYSetJoysticks(int n) {
    for (int i = 0;i < HID_MAX_GAMEPADS;i++) if (held[i] != 0 && n <= i) n = i + 1;
    count = n;
}
int KEYGetJoysticks(void) { return count; }
