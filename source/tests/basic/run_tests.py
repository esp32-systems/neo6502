#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run_tests.py
#       Purpose :   Run the firmware's own tests of BASIC, and of the API through it.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       Each .bsc file here is a program that stops if something is wrong. A line is added that writes a file, so if that
#       is there it got to the end. The programs are typed in, a line at a time, so nothing else is needed.
#
import glob,os,subprocess,sys,tempfile

here = os.path.dirname(os.path.abspath(__file__))
program = os.path.join(here,"..","..","..","build","neo")
bad = 0
for test in sys.argv[1:] or sorted(glob.glob(os.path.join(here,"*.bsc"))):
    lines = [ l.strip() for l in open(test).read().split("\n") ]
    lines = [ l for l in lines if l != "" and not l.startswith("'") ]
    lines += [ 'open output 7,"result.txt":print #7,"PASS":close 7','end' ]
    text,number = "new\n",0
    for l in lines:                                                                 # (A few have their own numbers.)
        if l[0].isdigit(): number,l = int(l.split(" ",1)[0]),l.split(" ",1)[1]
        else: number += 10
        text += "{0} {1}\n".format(number,l)
    text += "run\n"
    with tempfile.TemporaryDirectory() as card:
        subprocess.run([program,"-headless","-storage",card,"-speed","0","-frames",str(len(text) * 2 + 3000),"-type",text.replace("\n","\\n")],
                       stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL,timeout = 100)
        result = os.path.join(card,"result.txt")
        passed = os.path.exists(result) and "PASS" in open(result).read()
    print("{0:<16} {1}".format(os.path.basename(test),"PASS" if passed else "FAIL"))
    bad += not passed
sys.exit(1 if bad else 0)
