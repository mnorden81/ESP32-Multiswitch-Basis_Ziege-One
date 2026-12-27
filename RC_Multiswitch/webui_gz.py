#!/usr/bin/env python3
"""Weboberflaeche des RC-Multiswitch komprimieren (v5.24).

Quelle:   webui.h     (WEBUI_HTML, lesbarer Text, auch fuer den Pruefstand)
Erzeugt:  webui_gz.h  (WEBUI_HTML_GZ, gzip)

Die Firmware sendet nur die gzip-Fassung (Content-Encoding: gzip). Das
spart rund 80 KB Flash, der C3 mit esp32-Core 3.3.12 war sonst voll.
WEBUI_HTML selbst wird nicht mehr benutzt und landet nicht im Flash.
Nach jeder Aenderung an der Seite in webui.h im Sketch-Ordner aufrufen:
    python3 webui_gz.py          (die CI prueft mit --check)
Liegt im Sketch-Ordner, damit er in allen drei Repos gleich ist.
"""
import gzip, hashlib, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, 'webui.h')
DST = os.path.join(HERE, 'webui_gz.h')


def build():
    s = open(SRC, encoding='utf-8').read()
    m = re.search(r'R"HTML\((.*?)\)HTML"', s, re.S)
    html = m.group(1).encode('utf-8')
    gz = gzip.compress(html, compresslevel=9, mtime=0)
    h = hashlib.sha256(html).hexdigest()
    out = ['// webui_gz.h - ERZEUGT von webui_gz.py aus webui.h, nicht von Hand aendern.',
           '// Quelle sha256 %s, %d Bytes, gzip %d Bytes' % (h, len(html), len(gz)),
           '#pragma once', '#include <Arduino.h>', '',
           'static const size_t WEBUI_HTML_GZ_LEN = %d;' % len(gz),
           'static const uint8_t WEBUI_HTML_GZ[] PROGMEM = {']
    for i in range(0, len(gz), 20):
        out.append('  ' + ','.join('0x%02x' % b for b in gz[i:i + 20]) + ',')
    out.append('};')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    txt = build()
    if '--check' in sys.argv:
        cur = open(DST, encoding='utf-8').read() if os.path.exists(DST) else ''
        if cur != txt:
            print('webui_gz.h passt nicht zu webui.h: python3 webui_gz.py ausfuehren')
            sys.exit(1)
        print('webui_gz.h aktuell')
    else:
        open(DST, 'w', encoding='utf-8', newline='\n').write(txt)
        print('geschrieben: webui_gz.h')
