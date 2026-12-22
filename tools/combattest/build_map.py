#!/usr/bin/env python3
"""Builds H5X_CombatTest.h5m: a map that starts a battle by itself (see CombatTest.lua).

The map is 00-test.h5m (two towns, one human hero each) with the folder renamed, the map script
pointed at CombatTest.lua and the texts renamed. The archive is written with the sizes in the local
headers (no data descriptors), as the map editor and the game's map list require.

    python tools/combattest/build_map.py [--base PATH] [--out DIR ...]

By default it reads G:/__H5__/H5Xdev/Maps/00-test.h5m and writes H5X_CombatTest.h5m next to it and
in G:/__H5__/heroes-expansion/maps.
"""
import argparse
import os
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
OLD = "00-test"
NEW = "H5X_CombatTest"
DEFAULT_BASE = r"G:\__H5__\H5Xdev\Maps\00-test.h5m"
DEFAULT_OUT = [r"G:\__H5__\H5Xdev\Maps", r"G:\__H5__\heroes-expansion\maps"]

SCRIPT_XDB = """<?xml version="1.0" encoding="UTF-8"?>
<Script>
	<FileName href="CombatTest.lua"/>
	<ScriptText/>
</Script>
"""


def text16(s):
    return b"\xff\xfe" + s.encode("utf-16-le")


def build(base, out_dirs):
    src = zipfile.ZipFile(base)
    old_dir = "Maps/Multiplayer/%s/" % OLD
    new_dir = "Maps/Multiplayer/%s/" % NEW
    lua = open(os.path.join(HERE, "CombatTest.lua"), "rb").read()

    files = {}
    for info in src.infolist():
        if not info.filename.startswith(old_dir):
            raise SystemExit("unexpected entry " + info.filename)
        name = info.filename[len(old_dir):]
        data = src.read(info)
        if name.endswith(".txt") and data.startswith(b"\xff\xfe"):
            txt = data[2:].decode("utf-16-le")
            if OLD in txt:
                data = text16(txt.replace(OLD, "Combat test"))
        files[name] = data

    # the original map.xdb points at an empty script (H5X_MapScript.xdb) and its map.lua is unused
    xdb = files["map.xdb"].decode("utf-8")
    old_ref = '<MapScript href="H5X_MapScript.xdb#xpointer(/Script)"/>'
    if old_ref not in xdb:
        raise SystemExit("MapScript reference not found in map.xdb")
    files["map.xdb"] = xdb.replace(old_ref, '<MapScript href="MapScript.xdb#xpointer(/Script)"/>').encode("utf-8")
    files["MapScript.xdb"] = SCRIPT_XDB.encode("utf-8")
    files["CombatTest.lua"] = lua
    files.pop("map.lua", None)
    files["description.txt"] = text16("Starts a battle by itself, see tools/combattest in H5X_DLL.")

    for out_dir in out_dirs:
        os.makedirs(out_dir, exist_ok=True)
        path = os.path.join(out_dir, NEW + ".h5m")
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
            for name in sorted(files):
                zi = zipfile.ZipInfo(new_dir + name, date_time=(2026, 12, 19, 0, 0, 0))
                zi.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(zi, files[name])  # known size: written in the local header
        # check: no data descriptor (flag bit 3), every entry readable
        with zipfile.ZipFile(path) as z:
            assert z.testzip() is None
            assert all(not (i.flag_bits & 8) for i in z.infolist()), "data descriptor found"
        print("wrote", path, os.path.getsize(path), "bytes")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default=DEFAULT_BASE)
    ap.add_argument("--out", action="append")
    a = ap.parse_args()
    build(a.base, a.out or DEFAULT_OUT)
