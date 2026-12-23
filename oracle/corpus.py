#!/usr/bin/env python3
"""Turns downloaded TAS movies into the oracle's input files.

    corpus.py import MOVIES_DIR OUT_DIR

MOVIES_DIR is searched for fm2, fm3, fcm, fmv, bk2, tasproj and bkm files, also
inside zip files. OUT_DIR gets one .inp per distinct movie of the NTSC
cartridge from power-on, a .ram beside it if the movie says what RAM holds
then, and corpus.tsv, which lists every file found and why
it was left out, if it was.
"""
import base64
import gzip
import hashlib
import io
import os
import re
import struct
import sys
import zipfile

ROM_MD5 = "8e3630186e35d477231bf8fd50e54cdd"  # without the iNES header
FILE_MD5 = "811b027eaf99c2def7b933c5208636de"
ROM_HASHES = {
    ROM_MD5,
    FILE_MD5,
    "facee9c577a5262dbe33ac4930bb0b58c8c037f7",
    "ea343f4e445a9050d4b4fbac2c77d0693b1d0922",
    "33d23c2f2cfa4c9efec87f7bc1321ce3ce6c89bd",
    "f94bb9bb55f325d9af8a0fff80b9376d",
}
# The pad as the game reads it: A B Select Start Up Down Left Right, A on top.
A, B, SELECT, START, UP, DOWN, LEFT, RIGHT = (0x80 >> i for i in range(8))
RESET, POWER = 1, 2
NAMES = {"A": A, "B": B, "Select": SELECT, "Start": START, "Up": UP, "Down": DOWN, "Left": LEFT, "Right": RIGHT}


class Skip(Exception):
    pass


class Movie:
    def __init__(self, kind, frames, rom=None, emulator="", note="", ram=None):
        self.kind, self.frames, self.rom, self.emulator, self.note, self.ram = kind, frames, rom, emulator, note, ram


def reverse_bits(byte):
    return int(f"{byte:08b}"[::-1], 2)


def text_pad(text, order):
    return sum(bit for char, bit in zip(text, order) if char not in " .")


def fm2(data):
    head, _, body = data.partition(b"\n|")
    fields = {}
    for line in head.decode("utf-8", "replace").splitlines():
        key, _, value = line.partition(" ")
        fields.setdefault(key, value.strip())
    if fields.get("palFlag") == "1":
        raise Skip("PAL")
    if "savestate" in fields:
        raise Skip("starts from a savestate")
    rom = fields.get("romChecksum", "")
    if rom.startswith("base64:"):
        rom = base64.b64decode(rom[7:]).hex()
    ports = [fields.get("port0") == "1", fields.get("port1") == "1"]
    frames = []
    if fields.get("binary") == "1":
        size = 1 + sum(ports)
        if fields.get("fourscore") == "1":
            size = 5
        count = int(fields["length"]) if "length" in fields else len(body) // size
        for i in range(min(count, len(body) // size)):
            record = body[i * size : (i + 1) * size]
            pads = [reverse_bits(b) for b in record[1:]]
            if fields.get("fourscore") != "1" and not ports[0]:
                pads.insert(0, 0)
            frames.append((record[0], *(pads + [0, 0])[:2]))
    else:
        order = (RIGHT, LEFT, DOWN, UP, START, SELECT, B, A)
        for line in ("|" + body.decode("utf-8", "replace")).splitlines():
            part = line.split("|")
            if len(part) < 3 or not part[1].strip().isdigit():
                continue
            frames.append((int(part[1]), text_pad(part[2], order), text_pad(part[3], order) if len(part) > 3 else 0))
    return Movie("fm2", frames, rom, "FCEUX " + fields.get("emuVersion", ""), "new PPU" if fields.get("NewPPU") == "1" else "")


def fcm(data):
    version, flags = struct.unpack_from("<IB", data, 4)
    if version != 2:
        raise Skip(f"FCM version {version}")
    if flags & 4:
        raise Skip("PAL")
    count, _, size, _, start = struct.unpack_from("<5I", data, 12)
    order = (A, B, SELECT, START, UP, DOWN, LEFT, RIGHT)
    pads, frames, p, first = [0, 0, 0, 0], [], start, None
    commands = 0
    while p < min(start + size, len(data)):
        update = data[p]
        length = update >> 5 & 3
        delta = int.from_bytes(data[p + 1 : p + 1 + length], "little")
        p += 1 + length
        for _ in range(delta):
            frames.append((commands, pads[0], pads[1]))
            commands = 0
        if update & 0x80:
            command = update & 0x1F
            if command in (1, 2):
                commands |= RESET if command == 1 else POWER
                if first is None:
                    first = (len(frames), command)
        else:
            pads[update >> 3 & 3] ^= order[update & 7]
    frames.append((commands, pads[0], pads[1]))
    frames = (frames + [(0, 0, 0)] * count)[: max(count, 1)]
    if not flags & 2 and not (first and first[0] == 0):
        raise Skip("starts from a savestate")
    note = "" if first and first[0] == 0 else "no power-on command"
    # Starting is what the first command is for.
    frames[0] = (0, *frames[0][1:])
    return Movie("fcm", frames, data[32:48].hex(), "FCEU", note)


def fmv(data):
    if data[4] & 0x80:
        raise Skip("starts from a savestate")
    if data[5] & 0x20:
        raise Skip("FDS")
    order = (RIGHT, LEFT, UP, DOWN, B, A, SELECT, START)
    ports = [data[5] & 0x80, data[5] & 0x40]
    size = sum(map(bool, ports))
    if not size:
        raise Skip("no controllers")
    frames = []
    for i in range((len(data) - 144) // size):
        record = iter(data[144 + i * size : 144 + (i + 1) * size])
        pads = [sum(bit for n, bit in enumerate(order) if byte >> n & 1) for byte in (next(record) if port else 0 for port in ports)]
        frames.append((0, *pads))
    return Movie("fmv", frames, None, "Famtasia")


def bizhawk_log(text, key):
    groups = [g.split("|") for g in key.strip().strip("#").split("#")]
    groups = [[n for n in g if n] for g in groups]
    names = [n for g in groups for n in g]
    frames, seen = [], {}
    for line in text.splitlines():
        if not line.startswith("|"):
            continue
        if line in seen:
            frames.append(seen[line])
            continue
        # A number, such as SubNESHawk's reset cycle, counts as one button.
        cells = re.sub(r" *-?\d+,", ".", "".join(line.split("|")))
        command, pads = 0, [0, 0]
        for name, char in zip(names, cells):
            if char in ". ":
                continue
            player = re.fullmatch(r"P([12]) (\w+)", name)
            if name == "Reset":
                command |= RESET
            elif name == "Power":
                command |= POWER
            elif player and player[2] in NAMES:
                pads[int(player[1]) - 1] |= NAMES[player[2]]
        seen[line] = (command, *pads)
        frames.append(seen[line])
    return frames


def bk2(data):
    archive = zipfile.ZipFile(io.BytesIO(data))
    parts = {re.sub(r"\.(txt|json)$", "", n): archive.read(n).decode("utf-8-sig", "replace") for n in archive.namelist() if n.split(".")[0] in ("Header", "Input Log", "SyncSettings")}
    header = dict(line.partition(" ")[::2] for line in parts["Header"].splitlines())
    if header.get("StartsFromSavestate", "").lower() in ("1", "true"):
        raise Skip("starts from a savestate")
    if header.get("StartsFromSaveRam", "").lower() in ("1", "true"):
        raise Skip("starts from save RAM")
    if header.get("Platform", "NES") != "NES" or header.get("PAL", "").lower() in ("1", "true"):
        raise Skip("not an NTSC NES")
    key = re.search(r"LogKey:(.*)", parts["Input Log"])
    if not key:
        raise Skip("no LogKey")
    # What RAM holds at power-on, repeated to fill it: bytes or base64.
    pattern = re.search(r'"InitialWRamStatePattern":(?:\[([^\]]+)\]|"([^"]+)")', parts.get("SyncSettings", ""))
    ram = None
    if pattern:
        ram = bytes(int(v, 0) for v in pattern[1].replace('"', "").split(",")) if pattern[1] else base64.b64decode(pattern[2])
        ram = (ram * (0x800 // len(ram) + 1))[:0x800]
    rom = (header.get("SHA1") or header.get("MD5") or "").split(":")[-1].lower()
    return Movie("bk2", bizhawk_log(parts["Input Log"], key[1]), rom, f"BizHawk {header.get('emuVersion', '')} {header.get('Core', '')}", "power-on RAM" if ram else "", ram)


def bkm(data):
    text = data.decode("utf-8", "replace")
    header = dict(line.partition(" ")[::2] for line in text.splitlines() if not line.startswith("|"))
    order = (RIGHT, LEFT, DOWN, UP, START, SELECT, B, A)
    frames = []
    for line in text.splitlines():
        if line.startswith("|"):
            part = line.split("|")
            if part[1] not in (".", "", "0"):
                raise Skip("commands in a bkm")
            frames.append((0, text_pad(part[2], order), text_pad(part[3], order)))
    return Movie("bkm", frames, header.get("SHA1", "").strip().lower(), "BizHawk " + header.get("emuVersion", "") + " " + header.get("Core", ""))


def parse(data):
    if data[:2] == b"\x1f\x8b":
        data = gzip.decompress(data)
    if data[:4] == b"FCM\x1a":
        return fcm(data)
    if data[:4] == b"FMV\x1a":
        return fmv(data)
    if data[:2] == b"PK":
        return bk2(data)
    if data.startswith(b"version 3"):
        return fm2(data)
    if b"MovieVersion BizHawk" in data[:2000]:
        return bkm(data)
    raise Skip("unknown format")


def files(directory):
    for root, _, names in sorted(os.walk(directory)):
        for name in sorted(names):
            path = os.path.join(root, name)
            data = open(path, "rb").read()
            label = os.path.relpath(path, directory)
            if data[:2] == b"PK":
                inner = zipfile.ZipFile(io.BytesIO(data))
                members = [n for n in inner.namelist() if not n.endswith("/")]
                if not any(n.startswith("Input Log") for n in members):
                    for member in members:
                        yield label, member, inner.read(member)
                    continue
            yield label, name, data


def slug(label, member):
    base = os.path.splitext(label)[0].replace("submissions" + os.sep, "s").replace("userfiles" + os.sep, "u")
    return re.sub(r"[^A-Za-z0-9]+", "_", base).strip("_")


def main():
    if len(sys.argv) != 4 or sys.argv[1] != "import":
        sys.exit(__doc__)
    source, out = sys.argv[2:]
    os.makedirs(out, exist_ok=True)
    known, used, rows = {}, set(), []
    for label, member, data in files(source):
        name, movie, status = "", None, ""
        try:
            movie = parse(data)
            if movie.rom and movie.rom not in ROM_HASHES:
                raise Skip("another ROM")
            if not any(p1 or p2 for _, p1, p2 in movie.frames):
                raise Skip("no input")
            raw = b"".join(bytes((c & 3, p1, p2)) for c, p1, p2 in movie.frames)
            digest = hashlib.sha1(raw).hexdigest()
            if digest in known:
                raise Skip("same as " + known[digest])
            name = slug(label, member)
            while name in used:
                name += "x"
            used.add(name)
            known[digest] = name
            with open(os.path.join(out, name + ".inp"), "wb") as f:
                f.write(b"SMBI" + struct.pack("<I", len(movie.frames)) + raw)
            if movie.ram:
                with open(os.path.join(out, name + ".ram"), "wb") as f:
                    f.write(movie.ram)
            status = "ok" if movie.rom else "ok, ROM unknown"
        except Skip as reason:
            status = "skipped: " + str(reason)
        except Exception as error:  # a broken upload
            status = f"skipped: unreadable ({type(error).__name__}: {error})"
        resets = sum(1 for c, _, _ in movie.frames if c & 3) if movie else 0
        rows.append([name, status, movie.kind if movie else "", len(movie.frames) if movie else "", resets, movie.emulator if movie else "", movie.note if movie else "", label, member])
    with open(os.path.join(out, "corpus.tsv"), "w") as f:
        f.write("name\tstatus\tkind\tframes\tresets\temulator\tnote\tfile\tmember\n")
        for row in rows:
            f.write("\t".join(re.sub(r"\s+", " ", str(v)) for v in row) + "\n")
    print(sum(1 for r in rows if r[1].startswith("ok")), "movies of", len(rows), "files")


if __name__ == "__main__":
    main()
