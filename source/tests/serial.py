#!/usr/bin/env python3
#
#       The serial port, as a BASIC program uses it. Run it from anywhere, once build/neo is built.
#
import os, socket, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.normpath(os.path.join(HERE, "../../build/neo"))
WAIT = "repeat:until peek($ff00)=0"
TEXT = ("20 doke $ff04,19200:doke $ff06,0:poke $ff08,0:poke $ff01,15:poke $ff00,10:" + WAIT + "\\n"
        "30 for i=0 to 4:poke $7c00+i,72+i:next:doke $ff05,$7c00:doke $ff07,5\\n"
        "40 poke $ff01,14:poke $ff00,10:" + WAIT + "\\n"                        # Send HIJKL,
        "50 doke $ff05,$7c00:doke $ff07,5:poke $ff01,13:poke $ff00,10:" + WAIT + "\\n" # and send back the five that come.
        "60 doke $ff05,$7c00:doke $ff07,5:poke $ff01,14:poke $ff00,10:" + WAIT + "\\nrun\\n")
failed = 0

def Check(what, right, seen = ""):
    global failed
    print("{0:<34} : {1}".format(what, "right" if right else "WRONG {0}".format(seen)))
    failed += not right

def Receive(count, seconds = 25):
    got, end = b"", time.time() + seconds
    while len(got) < count and time.time() < end:
        try: got += s.recv(count - len(got))
        except socket.timeout: pass
    return got

with tempfile.TemporaryDirectory() as tmp:
    p = subprocess.Popen([PROGRAM, "-storage", tmp, "-headless", "-uart", "-type", TEXT],
                         env = dict(os.environ, SDL_VIDEODRIVER = "dummy", SDL_AUDIODRIVER = "dummy"), stdout = subprocess.DEVNULL, stderr = subprocess.DEVNULL)
    try:
        for _ in range(50):
            try: s = socket.create_connection(("127.0.0.1", 6511), 1);break
            except OSError: time.sleep(0.1)
        s.settimeout(0.2)
        got = Receive(5);Check("BASIC sends", got == b"HIJKL", got)
        s.sendall(b"12345")
        got = Receive(5);Check("and sends back what it receives", got == b"12345", got)
    finally: p.terminate();p.wait()
sys.exit(1 if failed else 0)
