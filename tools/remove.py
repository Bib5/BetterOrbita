#!/usr/bin/env python3
"""Asks Orbita, over the PS4's FTP server, to uninstall an app of which a new version was just copied. Orbita does it the
next time its home screen rests (ps4/main.cpp, REMOVE) and writes the answer to /data/orbita/removed.txt.

Usage: PS4_HOST=<address> tools/remove.py DCPS00002 [DCPS00001]. Orbita takes no other titles.
"""
import ftplib
import io
import os
import sys

titles = sys.argv[1:]
if not titles or not set(titles) <= {"DCPS00001", "DCPS00002"}:
    sys.exit(__doc__)
with ftplib.FTP() as ftp:
    ftp.connect(os.environ["PS4_HOST"], 2121, timeout=15)
    ftp.login()
    try:
        ftp.mkd("/data/orbita")
    except ftplib.error_perm:
        pass  # it is there
    ftp.storbinary("STOR /data/orbita/remove", io.BytesIO("".join(t + "\n" for t in titles).encode()))
print("asked for", ", ".join(titles))
