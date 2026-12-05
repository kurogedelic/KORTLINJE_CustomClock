#!/usr/bin/env python3
"""Send Wi-Fi credentials to the clock over USB serial. Needs pyserial.
The password is read without echo and is not printed."""
import getpass, glob, sys, time
import serial

ports = sorted(glob.glob("/dev/cu.usbmodem*"))
if not ports:
    sys.exit("no /dev/cu.usbmodem* port")
ssid = input("SSID: ").strip()
password = getpass.getpass("Password: ")
s = serial.Serial(ports[0], 115200, timeout=0.2)
time.sleep(0.5)
s.reset_input_buffer()
s.write(f"wifi {ssid}\t{password}\n".encode())
out, t = b"", time.time()
while time.time() - t < 15:
    out += s.read(4096)
    if b"ip=" in out and b"ip=-" not in out:
        break
    if time.time() - t > 10:
        s.write(b"status\n")
        time.sleep(1)
text = out.decode(errors="replace").replace(password, "***") if password else out.decode(errors="replace")
print(text)
