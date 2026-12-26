#!/usr/bin/env python3
#
#       The serial port : the firmware's link, as nxmit uses it, and then BASIC's own use of the port. Run it from anywhere,
#       once build/neo is built.
#
import os, socket, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.normpath(os.path.join(HERE, "../../build/neo"))
DATA = bytes((i * 7 + (i >> 8)) & 255 for i in range(3000))
WAIT = "repeat:until peek($ff00)=0"
TEXT = ("10 poke $ff01,5:poke $ff00,1:" + WAIT + "\\n"                          # The link, until it is told to stop
        "20 doke $ff04,19200:doke $ff06,0:poke $ff08,0:poke $ff01,15:poke $ff00,10:" + WAIT + "\\n"
        "30 for i=0 to 4:poke $7c00+i,72+i:next:doke $ff05,$7c00:doke $ff07,5\\n"
        "40 poke $ff01,14:poke $ff00,10:" + WAIT + "\\n"                        # Send HIJKL,
        "50 doke $ff05,$7c00:doke $ff07,5:poke $ff01,13:poke $ff00,10:" + WAIT + "\\n" # and send back the five that come.
        "60 doke $ff05,$7c00:doke $ff07,5:poke $ff01,14:poke $ff00,10:" + WAIT + "\\nrun\\n")
failed = 0

def Check(what, right, seen = ""):
    global failed
    print("{0:<34} : {1}".format(what, "right" if right else "WRONG {0}".format(seen)))
    failed += not right

def Receive(count, seconds = 6):
    got, end = b"", time.time() + seconds
    while len(got) < count and time.time() < end:
        try: got += s.recv(count - len(got))
        except socket.timeout: pass
    return got

def Packet(command, data = b"", damage = 0):
    body = bytes([command]) + data
    s.sendall(bytes([len(body), (sum(body) + damage) & 255]) + body)
    return Receive(1)

with tempfile.TemporaryDirectory() as tmp:
    p = subprocess.Popen([PROGRAM, "-storage", tmp, "-headless", "-uart", "-type", TEXT],
                         env = dict(os.environ, SDL_VIDEODRIVER = "dummy", SDL_AUDIODRIVER = "dummy"), stdout = subprocess.DEVNULL, stderr = subprocess.DEVNULL)
    try:
        for _ in range(50):
            try: s = socket.create_connection(("127.0.0.1", 6511), 1);break
            except OSError: time.sleep(0.1)
        s.settimeout(0.2)
        time.sleep(14)                                                          # It is typed at a person's speed.
        Check("A ping", Packet(9) == b"\x06")
        Check("An address", Packet(2, b"\x00\x60") == b"\x06")
        Check("A damaged packet is refused", Packet(1, b"abc", 1) == b"\x15")
        Check("3000 bytes", all(Packet(1, DATA[i:i + 200]) == b"\x06" for i in range(0, 3000, 200)))
        Check("Saving them", Packet(6, b"\x00\x60" + len(DATA).to_bytes(2, "little")) + Packet(7, b"\x08SENT.BIN") == b"\x06\x06")
        saved = [os.path.join(d, f) for d, _, names in os.walk(tmp) for f in names if f.lower() == "sent.bin"]
        Check("The file", bool(saved) and open(saved[0], "rb").read() == DATA, saved)
        Check("Leaving", Packet(0) == b"\x06")
        got = Receive(5);Check("BASIC sends", got == b"HIJKL", got)
        s.sendall(b"12345")
        got = Receive(5);Check("and sends back what it receives", got == b"12345", got)
    finally: p.terminate();p.wait()
sys.exit(1 if failed else 0)
