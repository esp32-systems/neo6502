#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Neo in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the Neo"
GREETING = "NEOCONTROL"
HAS = "start try turbo sound network profile regs load type joy mouse"
FRAME_RATE = 60
REGISTERS = [ "A","X","Y","S","P","PC" ]
FLAGS = ("P","NV-BDIZC")
JOYSTICK = { "left":1,"right":2,"up":4,"down":8,"a":16,"b":32,"x":64,"y":128 }
PLAYERS = { "1":"0","2":"1","3":"2","4":"3" }
START_WORD = "LOAD"
START_DIRECTORY = "/software/neo6502"
LOAD_AT = None
TYPING = (2,0)
