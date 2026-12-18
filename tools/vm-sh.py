#!/usr/bin/env python3
"""Roda um comando no MINIX via telnet (127.0.0.1:2323, aberto pelo run.sh), como root.
Uso: tools/vm-sh.py "<comando>" [timeout_s]
A senha do root na VM é lida de $MINIX_ROOT_PW (padrão: "minix"; só vale para
login pela rede, que exige senha). Linhas muito longas são truncadas pelo tty
do MINIX (~250 caracteres): para algo maior, sirva um script por HTTP.
"""
import os
import socket, sys, time, re

IAC, DONT, DO, WONT, WILL, SB, SE = 255, 254, 253, 252, 251, 250, 240

class T:
    def __init__(self):
        self.s = socket.create_connection(("127.0.0.1", 2323), timeout=10)
        self.s.settimeout(0.3)
        self.buf = b""

    def _filter(self, data):
        out = bytearray()
        i = 0
        while i < len(data):
            c = data[i]
            if c == IAC and i + 1 < len(data):
                cmd = data[i + 1]
                if cmd in (DO, DONT, WILL, WONT) and i + 2 < len(data):
                    opt = data[i + 2]
                    if cmd == DO:
                        self.s.sendall(bytes([IAC, WONT, opt]))
                    elif cmd == WILL:
                        self.s.sendall(bytes([IAC, DO if opt in (1, 3) else DONT, opt]))
                    i += 3
                    continue
                if cmd == SB:
                    j = data.find(bytes([IAC, SE]), i)
                    i = j + 2 if j >= 0 else len(data)
                    continue
                i += 2
                continue
            out.append(c)
            i += 1
        return bytes(out)

    def until(self, pat, timeout):
        end = time.time() + timeout
        while time.time() < end:
            m = re.search(pat, self.buf)
            if m:
                out, self.buf = self.buf[:m.end()], self.buf[m.end():]
                return out.decode(errors="replace"), True
            try:
                d = self.s.recv(65536)
                if not d:
                    break
                self.buf += self._filter(d)
            except socket.timeout:
                pass
        return self.buf.decode(errors="replace"), False

    def send(self, text):
        self.s.sendall(text.encode())

def main():
    cmd = sys.argv[1]
    timeout = float(sys.argv[2]) if len(sys.argv) > 2 else 120
    t = T()
    out, ok = t.until(rb"login: ", 20)
    if not ok:
        print(out); print("[no login prompt]"); sys.exit(2)
    t.send("root\r")
    out, ok = t.until(rb"# $|Password:", 20)
    if "Password" in out:
        t.send(os.environ.get("MINIX_ROOT_PW", "minix") + "\r")
        out, ok = t.until(rb"# $|incorrect", 20)
        if not ok or "incorrect" in out:
            print(out); print("[login failed]"); sys.exit(2)
    t.send("PS1='MXP# '; stty -echo\r")
    t.until(rb"MXP# ", 10)
    t.send(cmd + "; echo __RC=$?__\r")
    out, ok = t.until(rb"__RC=\d+__", timeout)
    print(out.replace("\r", ""))
    if not ok:
        print("[TIMEOUT]")
    t.send("exit\r")

main()
