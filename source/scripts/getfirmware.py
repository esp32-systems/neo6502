#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getfirmware.py
#       Purpose :   Copy the Neo6502 firmware's own code into components/firmware.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getfirmware.py <directory of neo6502-firmware>
#
#       Its serial link is left out, as control.py does what it did.
#
#       It must have been built, as some of what is copied (include/data) is made by building it. Nothing in it is
#       changed. hardware.h there is this project's own, and is kept.
#
import os,shutil,sys

if len(sys.argv) != 2: sys.exit("getfirmware.py <directory of neo6502-firmware>")
common = os.path.join(sys.argv[1],"core","firmware","common")
if not os.path.exists(os.path.join(common,"include","data","dispatch_code.h")): sys.exit(common + " isn't there, or hasn't been built")
target = os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","components","firmware")
hardware = open(os.path.join(target,"include","hardware.h")).read()
for part,source in (("src",os.path.join("sources","interface")),("include","include")):
    shutil.rmtree(os.path.join(target,part))
    shutil.copytree(os.path.join(common,source),os.path.join(target,part),ignore = shutil.ignore_patterns(".gitkeep","serialmanager.cpp"))
open(os.path.join(target,"include","hardware.h"),"w").write(hardware)
print("Copied. Any function that is new and isn't found belongs in components/neo/src/neo_firmware.cpp")
