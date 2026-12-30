#!/usr/bin/env python3
"""Käynnistä R5:n omia presettejä Winellä. Ei muuta R5:n tiedostoja."""
import argparse
import os
from pathlib import Path
import select
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

def stop(child):
    if child.poll() is None:
        child.terminate()
        try:
            child.wait(timeout=3)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ids", nargs="*", help="XML:n Scene id -tunnukset järjestyksessä")
    parser.add_argument("--root", type=Path, help="local-r5-hakemisto")
    parser.add_argument("--list", metavar="HAKU", help="listaa tunnukset, esim. --list raytrace")
    parser.add_argument("--seconds", type=int, default=15, help="vaihtoväli sekunteina, 0 = käsin")
    parser.add_argument("--fs", action="store_true", help="kokoruutu")
    args = parser.parse_args()
    roots = [args.root] if args.root else [Path.cwd(), Path(__file__).resolve().parent, Path('local-r5')]
    root = next((p.resolve() for p in roots if (p/'R5.exe').is_file()), None)
    if not root:
        parser.error("R5.exe puuttuu. Anna --root ~/Code/Skreensaver/local-r5")
    if args.seconds < 0:
        parser.error("Vaihtoväli ei voi olla negatiivinen")
    ids = set()
    for path in sorted((root/'scenes').glob('*.xml')):
        try:
            tree = ET.parse(path)
        except ET.ParseError as exc:
            print(path, exc, file=sys.stderr)
            continue
        for scene in tree.iter('Scene'):
            sid = scene.get('id')
            filename = scene.findtext('Filename', '').replace('\\\\','/')
            if sid and scene.findtext('Data/Type') == 'scene' and (root/'scenes'/filename).is_file():
                ids.add(sid)
    if args.list is not None:
        for sid in sorted(ids):
            if args.list.casefold() in sid.casefold():
                print(sid)
        return 0
    playlist = args.ids or ['raytrace_purpleballs','metamorph_scheme37','tex_tunnel_greybricks']
    for sid in playlist:
        if sid not in ids:
            parser.error(f"Tuntematon presetti {sid!r}. Tarkista --list HAKU")
    i = 0
    terminal = sys.stdin.isatty()
    print("Terminaali: n + Enter seuraava, p + Enter edellinen, q + Enter lopetus. Ctrl+C lopettaa.")
    while True:
        sid = playlist[i]
        print(f"[{i+1}/{len(playlist)}] {sid}", flush=True)
        cmd = ['wine','./R5.exe','-nonet','-nosettings','-noupdater','-scene',sid,'-renderlist',sid]
        if args.fs:
            cmd.append('-fs')
        try:
            child = subprocess.Popen(cmd, cwd=root, stdin=subprocess.DEVNULL,
                                     env={'WINEDEBUG':'-all', **os.environ})
        except FileNotFoundError:
            parser.error("wine-komentoa ei löydy")
        deadline = time.monotonic() + args.seconds
        try:
            while True:
                result = child.poll()
                if result is not None:
                    print(f"R5 sulkeutui (paluuarvo {result}).")
                    return result
                if args.seconds and len(playlist)>1 and time.monotonic() >= deadline:
                    i = (i+1) % len(playlist)
                    break
                if not terminal:
                    time.sleep(.15)
                    continue
                if not select.select([sys.stdin],[],[],.15)[0]:
                    continue
                line = sys.stdin.readline()
                key = line.strip().lower()
                if not line or key == 'q':
                    return 0
                if key in ('n','p',''):
                    i = (i+(-1 if key=='p' else 1)) % len(playlist)
                    break
        finally:
            stop(child)

if __name__ == '__main__':
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print("Lopetettu.")
        sys.exit(130)
