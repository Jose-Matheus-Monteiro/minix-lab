#!/usr/bin/env python3
"""Controle da VM pelo monitor do QEMU (socket criado pelo run.sh).
Uso:   vm-monitor.py type "<text>"   -> type text (use \\n in the string for Enter)
       vm-monitor.py shot <out.png>  -> screendump to PNG
       vm-monitor.py cmd "<monitor command>"
"""
import os, socket, sys, time
from PIL import Image

SOCK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".qemu-monitor.sock")

KEYS = {
    " ": "spc", "\n": "ret", "-": "minus", "=": "equal", "/": "slash", ".": "dot",
    ",": "comma", ";": "semicolon", "'": "apostrophe", "`": "grave_accent",
    "[": "bracket_left", "]": "bracket_right", "\\": "backslash", "\t": "tab",
}
SHIFT = {
    "!": "1", "@": "2", "#": "3", "$": "4", "%": "5", "^": "6", "&": "7", "*": "8",
    "(": "9", ")": "0", "_": "minus", "+": "equal", "{": "bracket_left",
    "}": "bracket_right", "|": "backslash", ":": "semicolon", '"': "apostrophe",
    "<": "comma", ">": "dot", "?": "slash", "~": "grave_accent",
}

def conn():
    s = socket.socket(socket.AF_UNIX)
    s.connect(SOCK)
    s.settimeout(1)
    time.sleep(0.2)
    try:
        s.recv(65536)
    except socket.timeout:
        pass
    return s

def cmd(s, c):
    s.sendall((c + "\n").encode())
    time.sleep(0.05)
    out = b""
    try:
        while True:
            d = s.recv(65536)
            if not d:
                break
            out += d
    except socket.timeout:
        pass
    return out.decode(errors="replace")

def key_for(ch):
    if ch in KEYS:
        return KEYS[ch]
    if ch in SHIFT:
        return "shift-" + SHIFT[ch]
    if ch.isupper():
        return "shift-" + ch.lower()
    return ch

def main():
    s = conn()
    if sys.argv[1] == "type":
        text = sys.argv[2].replace("\\n", "\n")
        for ch in text:
            s.sendall(("sendkey %s\n" % key_for(ch)).encode())
            time.sleep(0.03)
        time.sleep(0.3)
    elif sys.argv[1] == "shot":
        ppm = sys.argv[2] + ".ppm"
        cmd(s, "screendump " + ppm)
        time.sleep(0.5)
        Image.open(ppm).save(sys.argv[2])
        print(sys.argv[2])
    else:
        print(cmd(s, sys.argv[2]))

main()
