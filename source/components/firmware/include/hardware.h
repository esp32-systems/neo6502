// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      hardware.h
//      Purpose :   What the firmware's own code includes, instead of the PC emulator's
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is the Pico's version that is wanted, such as the sound at the start, without the Pico.
//
#pragma once

#include <algorithm>

#define PICO
#define __time_critical_func(f)     f
#define __not_in_flash_func(f)      f
#undef DEBUGLOG
#define DEBUGLOG(...)               ((void)0)
