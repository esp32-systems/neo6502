// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_video.c
//      Purpose :   The picture : 320 x 240, each pixel three by three of the display
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A task on core 1 draws it at the end of a frame, from the firmware's memory, as the Pico does. The PC does it at once. A
//      line the same as it was isn't drawn again.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "neo_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

#define CURSOR          (16)
#define WIDTH           (NEO_WIDTH * 3)
#define LEFT            ((DSP_WIDTH - WIDTH) / 2 * DSP_BYTES_PER_PIXEL)

static volatile bool redraw = true;                                                 // The next frame, all of it
static uint8_t *seen;                                                               // What is on the display
static uint8_t line[NEO_WIDTH] __attribute__((aligned(4)));

static void KEEPINRAM(_Line)(const uint32_t *colours,int y) {
    uint8_t *buffer = DSPRowBuffer();
    uint32_t *to = (uint32_t *)(buffer + LEFT);
    for (const uint8_t *p = line;p < line + NEO_WIDTH;p += 4,to += 9) {
        const uint32_t a = colours[p[0]],b = colours[p[1]],c = colours[p[2]],d = colours[p[3]];
        to[0] = a | (a << 24);to[1] = (a >> 8) | (a << 16);to[2] = (a >> 16) | (b << 8);
        to[3] = b | (b << 24);to[4] = (b >> 8) | (c << 16);to[5] = (c >> 16) | (c << 8);
        to[6] = c | (d << 24);to[7] = (d >> 8) | (d << 16);to[8] = (d >> 16) | (d << 8);
    }
    DSPRowOutput(buffer,LEFT,WIDTH * DSP_BYTES_PER_PIXEL,y * 3,3);
}

static void KEEPINRAM(_Do)(void) {
    static uint32_t was = 0;
    uint32_t version;
    const uint32_t *colours = FWPalette(&version);
    const bool all = redraw || version != was;
    redraw = false;was = version;
    int cx,cy;
    const uint8_t *cursor = FWCursor(&cx,&cy);
    for (int y = 0;y < NEO_HEIGHT;y++) {
        memcpy(line,graphicsMemory + y * NEO_WIDTH,NEO_WIDTH);
        if (cursor != NULL && y >= cy && y < cy + CURSOR) {
            const uint8_t *from = cursor + (y - cy) * CURSOR;
            for (int i = 0;i < CURSOR;i++) if (from[i] != 0xFF && cx + i >= 0 && cx + i < NEO_WIDTH) line[cx + i] = from[i];
        }
        if (!all && memcmp(line,seen + y * NEO_WIDTH,NEO_WIDTH) == 0) continue;
        memcpy(seen + y * NEO_WIDTH,line,NEO_WIDTH);
        _Line(colours,y);
    }
}

#ifdef RUNTIME

static bool _TaskInitialise(void) { return true; }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }
void VIDFrame(void) { _Do(); }

#else

#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static bool isDrawing = false;
static TaskHandle_t task = NULL;

static void _Task(void *arg) {
    while (true) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        if (!__atomic_load_n(&isDrawing,__ATOMIC_ACQUIRE)) continue;
        _Do();
        __atomic_store_n(&isDrawing,false,__ATOMIC_RELEASE);
    }
}

bool VIDReady(void) { return !__atomic_load_n(&isDrawing,__ATOMIC_ACQUIRE); }
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    while (!VIDReady()) vTaskDelay(1);
}
void VIDFrame(void) {
    if (!VIDReady()) return;
    __atomic_store_n(&isDrawing,true,__ATOMIC_RELEASE);
    xTaskNotifyGive(task);
}
static bool _TaskInitialise(void) {
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = calloc(NEO_HEIGHT,NEO_WIDTH);
    return seen != NULL && _TaskInitialise();
}

void VIDRedraw(void) { redraw = true; }
