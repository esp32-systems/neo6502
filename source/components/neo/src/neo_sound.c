// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_sound.c
//      Purpose :   The firmware's samples, made into the sound output's
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The Pico gives a sample to its speaker at each 256 x 32 of its clocks (252MHz), which is 30762 a second. The firmware
//      works out its pitches from another number (31623), so that is what it is told here, and it is out by as much as a real one.
//

#include "common_module.h"
#include "neo_module.h"

#define NEO_RATE        (252000000.0f / 32 / 256)
#define LEVEL           (110.0f)                                                    // Of 127

static float step = 0,left = 0;                                                     // The Pico's samples for one of ours, and left of this one
static int sample = 0;

bool AUDInitialise(int sampleRate) { step = NEO_RATE / sampleRate;return true; }

void KEEPINRAM(AUDFill)(int16_t *stereo,int frames) {
    static float steady = 0;
    for (;frames > 0;frames--) {
        float wanted = step,total = 0;                                              // The average of it over the time
        while (wanted > left) {
            total += sample * left;wanted -= left;
            sample = FWSample();left = 1.0f;
        }
        total += sample * wanted;left -= wanted;
        const float y = total / step * LEVEL;
        steady += (y - steady) * 0.0005f;                                           // Nothing below about 4Hz
        const float x = y - steady;
        const int16_t s = (x > 32767.0f) ? 32767 : (x < -32768.0f) ? -32768 : (int16_t)x;
        *stereo++ = s;*stereo++ = s;
    }
}
