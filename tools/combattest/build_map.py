#!/usr/bin/env python3
"""Builds H5X_CombatTest.h5m: a map that starts a battle by itself (see CombatTest.lua).

The map is 00-test.h5m (two towns, one human hero each) with the folder renamed, the map script
pointed at CombatTest.lua and the texts renamed. The archive is written with the sizes in the local
headers (no data descriptors), as the map editor and the game's map list require.

The TEST_HERO and TEST_PARTNERS of CombatTest.lua are put in the reserve of player 1 (the game only deploys a
reserve hero), found by their script names in the mod's hero files: rebuild the map after changing them, and play
player 1. Player 1 also gets two creature dwellings, one named and one unnamed (Vizir's Cap counts them).

    python tools/combattest/build_map.py [--base PATH] [--out DIR ...]

By default it reads G:/__H5__/H5Xdev/Maps/00-test.h5m and writes H5X_CombatTest.h5m next to it and
in G:/__H5__/heroes-expansion/maps.
"""
import argparse
import os
import re
import sys
import uuid
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
OLD = "00-test"
NEW = "H5X_CombatTest"
DEFAULT_BASE = r"G:\__H5__\H5Xdev\Maps\00-test.h5m"
DEFAULT_OUT = [r"G:\__H5__\H5Xdev\Maps", r"G:\__H5__\heroes-expansion\maps"]
HERO_DATA = r"G:\__H5__\heroes-expansion\game_data\heroes"

SCRIPT_XDB = """<?xml version="1.0" encoding="UTF-8"?>
<Script>
	<FileName href="CombatTest.lua"/>
	<ScriptText/>
</Script>
"""


# a hero of player 1's reserve, everything taken from its shared object (nothing overridden)
RESERVE_HERO = """<Item href="#n:inline(AdvMapHero)" id="item_%s">
					<AdvMapHero>
						<Pos><x>0</x><y>0</y><z>0</z></Pos>
						<Rot>0</Rot>
						<Floor>0</Floor>
						<Name/>
						<CombatScript/>
						<pointLights/>
						<Shared href="%s"/>
						<PlayerID>PLAYER_1</PlayerID>
						<Experience>0</Experience>
						<armySlots/>
						<artifactIDs/>
						<isUntransferable/>
						<OverrideMask>0</OverrideMask>
						<PrimarySkillMastery>MASTERY_BASIC</PrimarySkillMastery>
						<LossTrigger>
							<Action>
								<FunctionName/>
							</Action>
						</LossTrigger>
						<AllowQuickCombat>true</AllowQuickCombat>
					</AdvMapHero>
				</Item>"""

# a dwelling owned by player 1, in an empty corner of the map (it only has to be counted)
DWELLING = """<Item href="#n:inline(AdvMapDwelling)" id="item_%s">
			<AdvMapDwelling>
				<Pos><x>%d</x><y>%d</y><z>0</z></Pos>
				<Rot>0</Rot>
				<Floor>0</Floor>
				%s
				<CombatScript/>
				<pointLights/>
				<Shared href="%s"/>
				<PlayerID>PLAYER_1</PlayerID>
				<CaptureTrigger>
					<Action>
						<FunctionName/>
					</Action>
				</CaptureTrigger>
				<RandomCreatures>false</RandomCreatures>
				<creaturesEnabled/>
				<RndSource>RND_NONE</RndSource>
				<LinkToPlayer>PLAYER_NONE</LinkToPlayer>
				<LinkToTown/>
			</AdvMapDwelling>
		</Item>"""

DWELLINGS = [
    (10, 10, "<Name/>", "/MapObjects/Haven/PeasantHut.(AdvMapDwellingShared).xdb#xpointer(/AdvMapDwellingShared)"),
    (30, 10, "<Name>TestDwelling</Name>",
     "/MapObjects/Inferno/DemonGate.(AdvMapDwellingShared).xdb#xpointer(/AdvMapDwellingShared)"),
]


def text16(s):
    return b"\xff\xfe" + s.encode("utf-16-le")


def hero_href(name):
    """Shared object of the hero with this script name."""
    tag = ("<InternalName>%s</InternalName>" % name).encode()
    for root, _, names in os.walk(os.path.join(HERO_DATA, "MapObjects")):
        for n in names:
            if n.endswith(".xdb"):      # a few hero files miss the (AdvMapHeroShared) suffix
                with open(os.path.join(root, n), "rb") as f:
                    data = f.read()
                    if tag in data and b"<AdvMapHeroShared" in data:
                        rel = os.path.relpath(os.path.join(root, n), HERO_DATA).replace(os.sep, "/")
                        return "/%s#xpointer(/AdvMapHeroShared)" % rel
    raise SystemExit("no hero file with the script name " + name)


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
    xdb = xdb.replace(old_ref, '<MapScript href="MapScript.xdb#xpointer(/Script)"/>')

    # TEST_HERO = "name", TEST_PARTNERS = { "name", ... }
    names = []
    for line in re.findall(rb"^TEST_(?:HERO|PARTNERS) = (.*)$", lua, re.M):
        names += [n.decode() for n in re.findall(rb'"([^"]+)"', line.split(b"--")[0]) if n.decode() not in names]
    if names:
        if "<ReserveHeroes/>" not in xdb:
            raise SystemExit("no empty ReserveHeroes list in map.xdb")
        items = "".join(RESERVE_HERO % (str(uuid.uuid5(uuid.NAMESPACE_URL, n)).upper(), hero_href(n)) for n in names)
        # the first list is player 1's
        xdb = xdb.replace("<ReserveHeroes/>", "<ReserveHeroes>%s</ReserveHeroes>" % items, 1)
        print("reserve heroes of player 1:", ", ".join(names))

    if "<objects>" not in xdb:
        raise SystemExit("no objects list in map.xdb")
    dwellings = "".join(DWELLING % (str(uuid.uuid5(uuid.NAMESPACE_URL, "dwelling %d" % x)).upper(), x, y, name, shared)
                        for x, y, name, shared in DWELLINGS)
    xdb = xdb.replace("<objects>", "<objects>" + dwellings, 1)
    files["map.xdb"] = xdb.encode("utf-8")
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
