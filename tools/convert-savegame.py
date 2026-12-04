#!/usr/bin/env python3
"""
Converts Wolf4SDL savegames of the old format into the portable savegame
format, which works with every build (32/64-bit, Windows/Linux, any
compiler).

The old format stored each actor's animation state as its distance in
memory from a reference state. To know which state that was, the converter
reads the symbol table of the 32-bit Windows executable that wrote the
savegame (it must not be stripped).

Usage:
    convert-savegame.py OLD.EXE SAVEGAM0.WL6 [more savegames...] [-o OUTDIR]

The converted files get the same names, in OUTDIR (default: "converted").
The original files are never changed.

Needs Python 3.6 or newer, nothing else.
"""

import argparse
import os
import struct
import sys

MAPSIZE = 64
MAXSTATS = 400
MAXDOORS = 64
NUMAREAS = 37
NUMMAPS = 60

# Sizes in the old 32-bit layout (structures are packed with #pragma pack(1))
GAMETYPE_SIZE = 71
LRSTRUCT_SIZE = 16
OBJTYPE_SIZE = 73
STATOBJ_SIZE = 13
DOOROBJ_SIZE = 10
AC_BADOBJECT = -1

SAVEGAME_MAGIC = b"W4SP"
SAVEGAME_VERSION = 1


class ConvertError(Exception):
    pass


# ---------------------------------------------------------------------------
# PE/COFF symbol table
# ---------------------------------------------------------------------------

def read_state_symbols(exe_path):
    """Returns {address: name} of all animation states (s_*) in the exe."""
    with open(exe_path, "rb") as f:
        data = f.read()

    if data[:2] != b"MZ":
        raise ConvertError("%s is not a Windows executable" % exe_path)
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ConvertError("%s is not a Windows PE executable" % exe_path)

    machine, numsections, _, symtab, numsymbols, optsize, _ = struct.unpack_from("<HHIIIHH", data, pe + 4)
    if machine != 0x14C:
        raise ConvertError("%s is not a 32-bit (x86) executable" % exe_path)
    if symtab == 0 or numsymbols == 0:
        raise ConvertError("%s has no symbol table (it was stripped), "
                           "so the states can't be identified" % exe_path)

    opt = pe + 24
    if struct.unpack_from("<H", data, opt)[0] != 0x10B:
        raise ConvertError("unexpected PE format")
    imagebase = struct.unpack_from("<I", data, opt + 28)[0]

    sections = []
    sec = opt + optsize
    for i in range(numsections):
        vaddr = struct.unpack_from("<I", data, sec + i * 40 + 12)[0]
        sections.append(vaddr)

    strtab = symtab + numsymbols * 18
    states = {}
    i = 0
    while i < numsymbols:
        off = symtab + i * 18
        raw = data[off:off + 8]
        if raw[:4] == b"\0\0\0\0":
            stroff = struct.unpack_from("<I", raw, 4)[0]
            end = data.index(b"\0", strtab + stroff)
            name = data[strtab + stroff:end].decode("latin-1")
        else:
            name = raw.rstrip(b"\0").decode("latin-1")
        value, secnum, _, storage, numaux = struct.unpack_from("<IhHBB", data, off + 8)
        if name.startswith("_s_") and secnum > 0 and storage == 2:     # external symbol
            states[imagebase + sections[secnum - 1] + value] = name[1:]
        i += 1 + numaux

    if "s_grdstand" not in states.values() or "s_player" not in states.values():
        raise ConvertError("%s doesn't look like a Wolf4SDL executable "
                           "(states s_grdstand/s_player not found)" % exe_path)
    return states


# ---------------------------------------------------------------------------
# Old (32-bit) savegame
# ---------------------------------------------------------------------------

class Reader:
    def __init__(self, data, pos=0):
        self.data = data
        self.pos = pos

    def get(self, n):
        if self.pos + n > len(self.data):
            raise ConvertError("unexpected end of file")
        b = self.data[self.pos:self.pos + n]
        self.pos += n
        return b

    def unpack(self, fmt):
        return struct.unpack(fmt, self.get(struct.calcsize(fmt)))


OBJ_FIELDS = (  # name, struct format (old layout, in order)
    ("active", "i"), ("ticcount", "h"), ("obclass", "i"), ("state", "I"),
    ("flags", "I"), ("distance", "i"), ("dir", "i"), ("x", "i"), ("y", "i"),
    ("tilex", "H"), ("tiley", "H"), ("areanumber", "B"), ("viewx", "h"),
    ("viewheight", "H"), ("transx", "i"), ("transy", "i"), ("angle", "h"),
    ("hitpoints", "h"), ("speed", "i"), ("temp1", "h"), ("temp2", "h"),
    ("hidden", "h"), ("next", "I"), ("prev", "I"),
)
OBJ_FORMAT = "<" + "".join(f for _, f in OBJ_FIELDS)
assert struct.calcsize(OBJ_FORMAT) == OBJTYPE_SIZE


def parse_old_savegame(data, lrpack):
    """Parses the part after the 32 byte description. Returns a dict."""
    r = Reader(data, 32)
    s = {"description": data[:32], "lrpack": lrpack}
    s["gamestate"] = r.get(GAMETYPE_SIZE)
    s["levelratios"] = r.get(LRSTRUCT_SIZE * lrpack)
    s["tilemap"] = r.get(MAPSIZE * MAPSIZE)
    s["actorat"] = r.get(MAPSIZE * MAPSIZE * 2)
    s["areaconnect"] = r.get(NUMAREAS * NUMAREAS)
    s["areabyplayer"] = r.get(NUMAREAS)

    actors = []
    while True:
        values = struct.unpack(OBJ_FORMAT, r.get(OBJTYPE_SIZE))
        ob = dict(zip((n for n, _ in OBJ_FIELDS), values))
        if ob["active"] == AC_BADOBJECT:
            break
        actors.append(ob)
        if len(actors) > 150:
            raise ConvertError("too many actors")
    if not actors:
        raise ConvertError("no player in savegame")
    s["actors"] = actors

    s["laststatobj"] = r.unpack("<H")[0]
    statics = []
    for i in range(MAXSTATS):
        statics.append(r.unpack("<BBhIIB"))
    s["statics"] = statics
    s["doorposition"] = r.get(MAXDOORS * 2)
    s["doorobjlist"] = r.get(MAXDOORS * DOOROBJ_SIZE)
    (s["pwallstate"], s["pwalltile"], s["pwallx"], s["pwally"],
     s["pwalldir"], s["pwallpos"]) = r.unpack("<HBHHBH")
    s["checksum"] = r.unpack("<i")[0]
    s["musicoffset"] = r.unpack("<i")[0]
    if r.pos != len(data):
        raise ConvertError("%d unexpected bytes at the end" % (len(data) - r.pos))

    mapon = struct.unpack_from("<h", s["gamestate"], 2)[0]
    difficulty = struct.unpack_from("<h", s["gamestate"], 0)[0]
    if not (0 <= mapon < NUMMAPS and 0 <= difficulty <= 3):
        raise ConvertError("invalid game state")
    return s


def load_old_savegame(data):
    """Tries the Wolf3D (8 levels) and Spear of Destiny (20 levels) layouts."""
    errors = []
    for lrpack, game in ((8, "Wolfenstein 3D"), (20, "Spear of Destiny")):
        try:
            return parse_old_savegame(data, lrpack), game
        except (ConvertError, struct.error) as e:
            errors.append("%s: %s" % (game, e))
    raise ConvertError("not an old-format savegame of a 32-bit build (%s)" % "; ".join(errors))


# ---------------------------------------------------------------------------
# Portable savegame
# ---------------------------------------------------------------------------

def do_checksum(data):
    """Same as DoChecksum() in wl_main.cpp (int32 arithmetic)."""
    total = 0
    for i in range(len(data) - 1):
        total += data[i] ^ data[i + 1]
    return ((total + 0x80000000) & 0xFFFFFFFF) - 0x80000000


def build_portable_savegame(s, states):
    by_name = {}
    for addr, name in states.items():
        by_name[name] = addr
    grdstand = by_name["s_grdstand"]
    player = by_name["s_player"]

    out = bytearray()
    out += s["gamestate"] + s["levelratios"] + s["tilemap"] + s["actorat"]
    out += s["areaconnect"] + s["areabyplayer"]

    out += struct.pack("<H", len(s["actors"]))
    names = []
    for i, ob in enumerate(s["actors"]):
        ref = player if i == 0 else grdstand
        addr = (ref + ob["state"]) & 0xFFFFFFFF
        if addr not in states:
            raise ConvertError("actor %d: saved state doesn't match any state of the "
                               "executable (wrong .exe for this savegame?)" % i)
        name = states[addr].encode("ascii")
        names.append(states[addr])
        out += struct.pack("<ihi", ob["active"], ob["ticcount"], ob["obclass"])
        out += struct.pack("<B", len(name)) + name
        out += struct.pack("<IiiiiHHBhHiihhihhh",
                           ob["flags"], ob["distance"], ob["dir"], ob["x"], ob["y"],
                           ob["tilex"], ob["tiley"], ob["areanumber"], ob["viewx"],
                           ob["viewheight"], ob["transx"], ob["transy"], ob["angle"],
                           ob["hitpoints"], ob["speed"], ob["temp1"], ob["temp2"],
                           ob["hidden"])

    out += struct.pack("<H", s["laststatobj"])
    for tilex, tiley, shapenum, visspot, flags, itemnumber in s["statics"]:
        # the old format stored visspot as offset into spotvis
        vis = visspot if visspot < MAPSIZE * MAPSIZE else -1
        out += struct.pack("<BBhiIB", tilex, tiley, shapenum, vis, flags, itemnumber)

    out += s["doorposition"] + s["doorobjlist"]
    out += struct.pack("<HBHHBH", s["pwallstate"], s["pwalltile"], s["pwallx"],
                       s["pwally"], s["pwalldir"], s["pwallpos"])
    out += struct.pack("<i", s["musicoffset"])

    result = bytearray(s["description"])
    result += SAVEGAME_MAGIC + struct.pack("<HI", SAVEGAME_VERSION, len(out))
    result += out
    result += struct.pack("<i", do_checksum(out))
    return bytes(result), names


def old_checksum_ok(s):
    """Checks the checksum of the old savegame (covers only some parts)."""
    def chk(data, total):
        for i in range(len(data) - 1):
            total += data[i] ^ data[i + 1]
        return total

    c = 0
    c = chk(s["gamestate"], c)
    c = chk(s["levelratios"], c)
    c = chk(s["tilemap"], c)
    for i in range(0, len(s["actorat"]), 2):
        c = chk(s["actorat"][i:i + 2], c)
    c = chk(struct.pack("<H", s["laststatobj"]), c)
    # each static was checksummed separately, with visspot as stored
    for st in s["statics"]:
        c = chk(struct.pack("<BBhIIB", *st), c)
    c = chk(s["doorposition"], c)
    c = chk(s["doorobjlist"], c)
    for fmt, v in (("<H", s["pwallstate"]), ("<B", s["pwalltile"]), ("<H", s["pwallx"]),
                   ("<H", s["pwally"]), ("<B", s["pwalldir"]), ("<H", s["pwallpos"])):
        c = chk(struct.pack(fmt, v), c)
    c = ((c + 0x80000000) & 0xFFFFFFFF) - 0x80000000
    return c == s["checksum"]


def main():
    ap = argparse.ArgumentParser(description="Convert old Wolf4SDL savegames to the portable format.")
    ap.add_argument("exe", help="the 32-bit Windows executable that wrote the savegames")
    ap.add_argument("savegames", nargs="+", help="savegames to convert")
    ap.add_argument("-o", "--outdir", default="converted", help="output folder (default: converted)")
    ap.add_argument("-v", "--verbose", action="store_true", help="list the actors of each savegame")
    args = ap.parse_args()

    try:
        states = read_state_symbols(args.exe)
    except (ConvertError, OSError) as e:
        print("Error: %s" % e)
        return 1
    print("%s: %d animation states found" % (args.exe, len(states)))

    os.makedirs(args.outdir, exist_ok=True)
    failed = 0
    for path in args.savegames:
        name = os.path.basename(path)
        try:
            with open(path, "rb") as f:
                data = f.read()
            if data[32:36] == SAVEGAME_MAGIC:
                raise ConvertError("already in the portable format")
            s, game = load_old_savegame(data)
            result, names = build_portable_savegame(s, states)
            outpath = os.path.join(args.outdir, name)
            if os.path.abspath(outpath) == os.path.abspath(path):
                raise ConvertError("output would overwrite the original file")
            with open(outpath, "wb") as f:
                f.write(result)
            desc = s["description"].split(b"\0")[0].decode("latin-1")
            note = "" if old_checksum_ok(s) else " (note: the original checksum was already wrong)"
            print("%s: \"%s\", %s, %d actors -> %s%s" % (name, desc, game, len(names), outpath, note))
            if args.verbose:
                for i, n in enumerate(names):
                    ob = s["actors"][i]
                    print("    %3d  class %2d  %-18s hp %4d  tile %2d,%2d" %
                          (i, ob["obclass"], n, ob["hitpoints"], ob["tilex"], ob["tiley"]))
        except (ConvertError, OSError) as e:
            print("%s: not converted: %s" % (name, e))
            failed += 1
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
