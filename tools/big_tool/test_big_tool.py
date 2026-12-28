#!/usr/bin/env python3
"""Tests for otdu2_big_tool, with small made-up archives (no game data).

    python3 tools/big_tool/test_big_tool.py build/bin/otdu2_big_tool

The .map / .big bytes are laid out here by hand from docs/re/bigfile_spec.md,
without the C++ reader or writer, so a layout mistake does not cancel out.
Standard library only.
"""
import os
import struct
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

TOOL = None
KEY = bytes([0xD7, 0xA8, 0xE2, 0xD4])
MASK = (1 << 64) - 1


def path_hash(path):
    """Bit by bit version of the hash (the tool uses a table)."""
    value = 0xFAC432B10CD5E44A
    for byte in path.encode():
        top = (value >> 56) << 56
        for _ in range(8):
            top = ((top << 1) ^ (0x0060034000F0D50B if top >> 63 else 0)) & MASK
        value = (((value << 8) | byte) & MASK) ^ top
    return ((value & 0xFFFFFFFF) << 32) | (value >> 32)


def mask(data):
    return bytes(b ^ KEY[i % 4] for i, b in enumerate(data))


def make_map(entries, big_endian=True, compressed=False, count=None, num_hashes=None,
             offset_name="BigfileOffset"):
    """entries: list of (hash, size, offset)."""
    e = ">" if big_endian else "<"
    names = ["ARRAY_OF_File", "BigfileOffset", "CompressedSize", "Directory", "File", "Files",
             "Hashcodes", "OBJECT", "Position", "SINT32", "UINT64", "UncompressedSize",
             "Version"]
    pool, at = b"", {}
    for name in names:
        at[name] = len(pool)
        pool += name.encode() + b"\0"
    pool += b"A" * (-(28 + len(pool)) % 8)

    def record(type_word, name):
        return struct.pack(e + "II", type_word, at[name])

    def field(type_index, name, array=False):
        word = type_index * 2 | (0x80000000 if array else 0)
        # little endian files store the two words of a field record swapped
        return struct.pack(e + "II", word, at[name]) if big_endian else \
            struct.pack(e + "II", at[name], word)

    # record indices: 0 SINT32, 1 UINT64, 2 File (+ 3 fields), 6 Directory (+ 3 fields)
    types = record(0x00020004, "SINT32") + record(0x00040009, "UINT64")
    types += record(6 << 16 | 0x30, "File") + field(0, "UncompressedSize") + \
        field(0, "CompressedSize") + field(0, offset_name)
    types += record(10 << 16 | 0x30, "Directory") + field(0, "Version") + \
        field(1, "Hashcodes", True) + field(2, "Files", True)

    n = len(entries) if count is None else count
    nh = n if num_hashes is None else num_hashes
    data = struct.pack(e + "5I", 0, nh, 24, n, 24 + 8 * len(entries)) + b"AAAA"
    data += b"".join(struct.pack(e + "Q", h) for h, _, _ in entries)
    data += b"".join(struct.pack(e + "III", s, s if compressed else 0, o) for _, s, o in entries)
    types_at = 28 + len(pool)
    header = b"XMBF\x01\x01\0\0" + struct.pack(
        e + "5I", 28, types_at, types_at + len(types), 0, 6 * 2)
    return header + pool + types + data


def make_bank(size, stated=None):
    head = struct.pack("<II4s", 0x40, 0, b"KNAB") + bytes(12) + struct.pack("<I", stated or size)
    return head + bytes((i * 7) & 0xFF for i in range(size - len(head)))


def table_bank(size):
    """A bank with one file of 'size' bytes and the table that says where it is."""
    table_at, data_at = 0x48, 0x48 + 8 + 2 * 0x14
    header = b"KNAB" + struct.pack("<IIhh11iI", 0, 0, 0, 0, data_at + size, data_at + size, 4, 4, 1, 0, table_at,
                                   0, 0, 0, 0, data_at)
    table = struct.pack("<10i", data_at, size, 0, 0, 4, 0, 0, 0, 0, 0)
    return struct.pack("<II", 0x40, 0) + header + struct.pack("<II", len(table), 0) + table + b"d" * size


class BigToolTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.dir = Path(self.temp.name)
        self.big = self.dir / "a.big"
        self.map = self.dir / "a.map"
        self.out = self.dir / "out"
        self.names = self.dir / "names.txt"

    def run_tool(self, *args):
        result = subprocess.run([TOOL, *map(str, args)], capture_output=True, text=True, timeout=60)
        self.assertIn(result.returncode, (0, 1, 2), "crashed: %r" % result)
        for text in ("Sanitizer", "runtime error"):  # a sanitizer build can exit with 1 too
            self.assertNotIn(text, result.stderr)
        return result

    def build(self, files, gap=0, **options):
        """files: {path: payload}; 'gap' bytes between payloads shift the alignment."""
        blob, entries = b"", []
        for path, payload in files.items():
            blob += b"\xEE" * gap
            entries.append((path_hash(path), len(payload), len(blob)))
            blob += mask(payload)
        entries.sort()
        self.big.write_bytes(blob)
        self.map.write_bytes(make_map(entries, **options))
        self.names.write_text("\n".join(files) + "\n")
        return entries

    def files(self):
        return {"euro/bnk/car.bnk": make_bank(301), "euro/bnk/keys.xmb": b"XMBF" + bytes(33),
                "euro/bnk/empty.txt": b"", "euro/bnk/big.bin": os.urandom(2_500_001)}

    def snapshot(self):
        return {str(p.relative_to(self.dir)): p.is_symlink() or p.is_dir() or p.read_bytes()
                for p in self.dir.rglob("*")}

    def assert_fails(self, result, text):
        self.assertEqual(result.returncode, 1, result)
        self.assertIn(text, result.stdout + result.stderr)

    # --- good archives ---

    def test_known_hash(self):
        # The one published pair, computed by the tool and not only by this file.
        path = "euro/bnk/avatar/avatar_face_fx.bnk"
        self.assertEqual(path_hash(path), 0x29EB451710E98BEA)
        self.big.write_bytes(mask(b"hello"))
        self.map.write_bytes(make_map([(0x29EB451710E98BEA, 5, 0)]))
        for spelling in (path, "Euro\\Bnk\\Avatar\\AVATAR_FACE_FX.BNK", "./" + path, "/" + path):
            self.names.write_text(spelling + "\n")
            self.assertIn(path, self.run_tool("list", self.big, "-names", self.names).stdout)

    def test_round_trip(self):
        for big_endian in (True, False):
            for gap in (0, 1, 3):
                with self.subTest(big_endian=big_endian, gap=gap):
                    files = self.files()
                    self.build(files, gap=gap, big_endian=big_endian)
                    before = self.big.read_bytes(), self.map.read_bytes()
                    verify = self.run_tool("verify", self.map)
                    self.assertEqual(verify.returncode, 0, verify)
                    self.assertIn("1 banks (KNAB), 1 XMB", verify.stdout)
                    listing = self.run_tool("list", self.big, "-names", self.names)
                    self.assertIn("4 files, 4 with a known name", listing.stdout)
                    out = self.dir / ("out%d%d" % (big_endian, gap))
                    result = self.run_tool("extract", self.big, out, "-all", "-names", self.names)
                    self.assertEqual(result.returncode, 0, result)
                    for path, payload in files.items():
                        self.assertEqual((out / path).read_bytes(), payload, path)
                    self.assertEqual(sum(p.is_file() for p in out.rglob("*")), len(files))
                    self.assertEqual((self.big.read_bytes(), self.map.read_bytes()), before)

    def test_only_and_unknown_names(self):
        entries = self.build(self.files())
        unknown = "%016X" % path_hash("euro/bnk/keys.xmb")
        result = self.run_tool("extract", self.big, self.out, "-only", "Euro\\Bnk\\car.bnk",
                               "-only", unknown)
        self.assertEqual(result.returncode, 0, result)
        found = sorted(str(p.relative_to(self.out).as_posix()) for p in self.out.rglob("*") if p.is_file())
        self.assertEqual(found, ["__unknown/%s.bin" % unknown, "euro/bnk/car.bnk"])
        self.assertEqual(len(entries), 4)
        self.assert_fails(self.run_tool("extract", self.big, self.out, "-only", "no/such.bnk"),
                          "is not in the archive")

    def test_name_list_with_hashes(self):
        self.build(self.files())
        self.names.write_text('%016X "euro/bnk/car.bnk"\n0000000000000001 "euro/bnk/keys.xmb"\n'
                              % path_hash("euro/bnk/car.bnk"))
        result = self.run_tool("list", self.big, "-names", self.names)
        self.assertIn("1 with a known name", result.stdout)
        self.assertIn("1 names ignored", result.stderr)

    def test_empty_archive(self):
        self.build({})
        self.assertEqual(self.run_tool("verify", self.big).returncode, 0)

    # --- broken archives ---

    def test_wrong_magic(self):
        self.build(self.files())
        self.map.write_bytes(b"NOPE" + self.map.read_bytes()[4:])
        for command in (["list", self.big], ["verify", self.big], ["extract", self.big, self.out, "-all"]):
            self.assert_fails(self.run_tool(*command), "wrong magic")

    def test_map_truncated_at_every_byte(self):
        self.build({"a/b.bnk": make_bank(64), "a/c.bnk": make_bank(80)})
        data = self.map.read_bytes()
        for length in range(len(data)):
            self.map.write_bytes(data[:length])
            self.assertEqual(self.run_tool("verify", self.big).returncode, 1, length)

    def test_map_random_damage_never_crashes(self):
        import random
        rng = random.Random(1)
        self.build({"a/b.bnk": make_bank(64), "a/c.bnk": make_bank(80)})
        data = self.map.read_bytes()
        for _ in range(400):
            broken = bytearray(data)
            for _ in range(rng.randint(1, 6)):
                broken[rng.randrange(4, len(broken))] = rng.choice((0, 1, 0x7F, 0x80, 0xFF, rng.randrange(256)))
            self.map.write_bytes(broken)
            self.run_tool("verify", self.big)  # any clean exit code

    def test_big_truncated(self):
        files = self.files()
        self.build(files)
        self.big.write_bytes(self.big.read_bytes()[:-1])
        self.assert_fails(self.run_tool("verify", self.big), "outside of the archive")
        result = self.run_tool("extract", self.big, self.out, "-all", "-names", self.names)
        self.assert_fails(result, "outside of the archive")
        self.assertIn("3 extracted, 1 failed", result.stdout)
        self.assertFalse((self.out / "euro/bnk/big.bin").exists())
        self.assertEqual((self.out / "euro/bnk/car.bnk").read_bytes(), files["euro/bnk/car.bnk"])

    def test_missing_big_or_map(self):
        self.build(self.files())
        self.map.unlink()
        self.assert_fails(self.run_tool("verify", self.big), "cannot open the index")
        self.build(self.files())
        self.big.unlink()
        self.assert_fails(self.run_tool("verify", self.map), "cannot open the archive")

    def test_entries_outside(self):
        self.big.write_bytes(bytes(100))
        for size, offset in ((101, 0), (1, 100), (10, 95), (0xFFFFFFFF, 50), (1, 0x80000000),
                             (1, 0xFFFFFFFF), (0xFFFFFFFF, 0xFFFFFFFF)):
            with self.subTest(size=size, offset=offset):
                self.map.write_bytes(make_map([(1, size, offset)]))
                self.assert_fails(self.run_tool("verify", self.big), "outside of the archive")
                self.assert_fails(self.run_tool("extract", self.big, self.out, "-all"),
                                  "outside of the archive")
                self.assertFalse([p for p in self.out.rglob("*") if p.is_file()])

    def test_bad_counts(self):
        self.big.write_bytes(bytes(100))
        for count in (2, 0x10000000, 0x20000000, 0x80000000, 0xFFFFFFFF):
            self.map.write_bytes(make_map([(1, 1, 0)], count=count))
            self.assert_fails(self.run_tool("verify", self.big), "tables do not fit")
        self.map.write_bytes(make_map([(1, 1, 0), (2, 1, 1)], num_hashes=1))
        self.assert_fails(self.run_tool("verify", self.big), "1 hashes, 2 files")

    def test_crafted_index_is_cheap(self):
        # One long name shared by thousands of type records: used to take gigabytes.
        self.big.write_bytes(bytes(100))
        names, records = b"N" * 60000, struct.pack(">II", 0x00020004, 0) * 40000
        types_at = 28 + len(names)
        self.map.write_bytes(b"XMBF\x01\x01\0\0" + struct.pack(
            ">5I", 28, types_at, types_at + len(records), 0, 0) + names + records)
        self.assert_fails(self.run_tool("verify", self.big), "bad XMB header")
        # Hashes that all fell into one bucket of a hash table: used to take minutes.
        self.map.write_bytes(make_map([(i * 172933 * 1024, 0, 0) for i in range(1, 100001)]))
        start = time.monotonic()
        self.run_tool("list", self.big)
        self.assertLess(time.monotonic() - start, 5)

    def test_unknown_payloads(self):
        self.build({"a.bnk": make_bank(64)})
        self.big.write_bytes(make_bank(64))  # not masked, like the PS3 archives
        self.assert_fails(self.run_tool("verify", self.big), "no payload has a known signature")
        result = self.run_tool("extract", self.big, self.out, "-all")
        self.assertIn("may not be a PC archive", result.stderr)

    def test_name_list_oddities(self):
        self.build({"a.bnk": make_bank(64), "b\x1b[31m.bnk": b"x"})
        self.names.write_bytes(b"\xef\xbb\xbfa.bnk\r\nb\x1b[31m.bnk\r\n\xff\xfe.bnk\r\n")
        result = self.run_tool("list", self.big, "-names", self.names)
        self.assertIn("2 with a known name", result.stdout)
        self.assertNotIn("\x1b", result.stdout)
        self.assert_fails(self.run_tool("list", self.big, "-names", self.dir), "cannot open the name list")

    def test_overlap_duplicate_and_bank_size(self):
        self.big.write_bytes(bytes(100))
        self.map.write_bytes(make_map([(1, 20, 0), (2, 20, 10)]))
        self.assert_fails(self.run_tool("verify", self.big), "overlaps another entry")
        self.map.write_bytes(make_map([(1, 20, 0), (1, 20, 40)]))
        self.assert_fails(self.run_tool("verify", self.big), "duplicate hash")
        self.build({"a.bnk": make_bank(64, stated=65)})
        self.assert_fails(self.run_tool("verify", self.big), "states another size")

    def test_unsupported_formats_are_refused(self):
        self.build(self.files(), compressed=True)
        self.assert_fails(self.run_tool("verify", self.big), "compressed payloads")
        self.build(self.files(), offset_name="Position")
        self.assert_fails(self.run_tool("verify", self.big), "unknown record layout")

    def test_offset_above_2_gb(self):
        payload, offset = make_bank(4000), 0xC0000001
        with open(self.big, "wb") as f:  # sparse on macOS and Linux
            f.seek(offset)
            f.write(mask(payload))
        self.map.write_bytes(make_map([(path_hash("far.bnk"), len(payload), offset)]))
        result = self.run_tool("verify", self.big)
        self.assertEqual(result.returncode, 0, result)
        self.assertIn("1 banks (KNAB)", result.stdout)
        self.assertIn("%d bytes unused" % offset, result.stdout)
        self.assertEqual(self.run_tool("extract", self.big, self.out, "-only", "far.bnk").returncode, 0)
        self.assertEqual((self.out / "far.bnk").read_bytes(), payload)

    # --- extract stays inside the output folder ---

    def test_unsafe_names(self):
        for name in ("../evil.bnk", "a/../../evil.bnk", "a/..", "..", "a//b.bnk", "c:/evil.bnk",
                     "a/b.bnk:stream", "a/./b", "a/b.", "a/... /b", "a/\x01b",
                     "con", "a/nul.bnk", "aux/x.bnk", "com1.txt", "lpt1 .bnk", "conin$", "a/b*.bnk"):
            with self.subTest(name=name):
                self.build({name: b"evil"})
                before = self.snapshot()
                for option in (["-all", "-names", self.names], ["-only", name]):
                    self.assert_fails(self.run_tool("extract", self.big, self.out, *option), "unsafe name")
                after = self.snapshot()
                after.pop("out")
                before.pop("out", None)
                self.assertEqual(after, before)

    def test_absolute_name_lands_inside(self):
        # A leading slash is not part of a game path: it is dropped, like the game's own lookups.
        target = self.dir / "abs.bnk"
        self.build({target.as_posix().lower().lstrip("/"): b"data"})
        self.run_tool("extract", self.big, self.out, "-only", target.as_posix())
        self.assertFalse(target.exists())
        self.assertEqual(len([p for p in self.out.rglob("*") if p.is_file()]), 1)

    @unittest.skipIf(os.name == "nt", "symlinks need extra rights on Windows")
    def test_symlinks_are_not_followed(self):
        outside = self.dir / "outside"
        outside.mkdir()
        self.build({"link/evil.bnk": b"evil", "file.bnk": b"evil"})
        self.out.mkdir()
        (self.out / "link").symlink_to(outside)
        (self.out / "file.bnk").symlink_to(outside / "file.bnk")  # dangling
        result = self.run_tool("extract", self.big, self.out, "-all", "-names", self.names)
        self.assert_fails(result, "0 extracted, 2 failed")
        self.assertEqual(list(outside.iterdir()), [])

    def test_never_overwrites(self):
        self.build({"a/b.bnk": b"new"})
        (self.out / "a").mkdir(parents=True)
        (self.out / "a/b.bnk").write_bytes(b"old")
        self.assert_fails(self.run_tool("extract", self.big, self.out, "-only", "a/b.bnk"), "already exists")
        self.assertEqual((self.out / "a/b.bnk").read_bytes(), b"old")

    # --- find: the engine's own file system (GSFile) on top of the archives ---

    def make_game(self, archives, loose=()):
        """archives: {stem: {path: bytes}}, loose: {path: bytes}."""
        game = self.dir / "game"
        (game / "Euro" / "Bnk").mkdir(parents=True)
        for stem, files in archives.items():
            entries, data = [], b""
            for path, payload in files.items():
                entries.append((path_hash(path), len(payload), len(data)))
                data += mask(payload)
            (game / (stem + ".map")).write_bytes(make_map(entries))
            (game / (stem + ".big")).write_bytes(data)
        self.write_tree(game, dict(loose))
        return game

    def write_tree(self, folder, files):
        for path, payload in files.items():
            (folder / path).parent.mkdir(parents=True, exist_ok=True)
            (folder / path).write_bytes(payload)

    def test_find_order(self):
        """Mod folder, then the packages in their order, loose file, archive."""
        path = "euro/bnk/vehicles/car.bin"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11}})
        mods = self.dir / "mods"
        mods.mkdir()

        def size():
            result = self.run_tool("find", game, "Euro\\Bnk\\Vehicles/CAR.bin", "-mods", mods)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("1 read from the file cache", result.stdout)
            line = next(x for x in result.stdout.splitlines() if " bytes from " in x)
            return int(line.split(": ")[1].split()[0]), line

        self.assertEqual(size()[0], 11)
        self.assertIn("bigfile_EU_1:%016X" % path_hash(path), size()[1])
        self.write_tree(game, {"Euro/Bnk/Vehicles/Car.bin": b"l" * 22})
        self.assertEqual(size()[0], 22)
        self.write_tree(mods / "packages", {"low/" + path: b"p" * 33, "high/" + path: b"q" * 44})
        self.assertEqual(size()[0], 22)  # not enabled
        (mods / "enabled.txt").write_text("high\nlow\n")
        self.assertEqual(size()[0], 44)
        (mods / "enabled.txt").write_text("low\n")
        self.assertEqual(size()[0], 33)
        self.write_tree(mods, {path: b"m" * 55})
        self.assertEqual(size()[0], 55)

    def test_find_in_several_archives(self):
        game = self.make_game({
            "bigfile_EU_1": {"euro/a.bin": b"1" * 5, "euro/both.bin": b"1" * 6},
            "bigfile_EU_2": {"euro/b.bin": b"2" * 7, "euro/empty.bin": b""},
            "TDU2v9": {"euro/both.bin": b"3" * 8},
        })
        result = self.run_tool("find", game, "Euro/a.bin", "./Euro//b.bin", "euro/both.bin",
                               "euro/empty.bin")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        for text in ("a.bin: 5 bytes from bigfile_EU_1", "b.bin: 7 bytes from bigfile_EU_2",
                     "both.bin: 8 bytes from TDU2v9", "empty.bin: 0 bytes from bigfile_EU_2"):
            self.assertIn(text, result.stdout)

    def test_find_missing_and_damaged(self):
        game = self.make_game({"bigfile_EU_1": {"euro/a.bin": b"1" * 5},
                               "bigfile_EU_2": {"euro/b.bin": b"2" * 7}})
        result = self.run_tool("find", game, "euro/none.bin")
        self.assertEqual(result.returncode, 1)
        self.assertIn("euro/none.bin: not found", result.stdout)
        # A damaged archive is left out, the others still work.
        (game / "bigfile_EU_2.map").write_bytes(b"not a map")
        (game / "alone.map").write_bytes(b"no .big next to it")
        result = self.run_tool("find", game, "euro/a.bin", "euro/b.bin")
        self.assertEqual(result.returncode, 1)
        self.assertIn("euro/a.bin: 5 bytes", result.stdout)
        self.assertIn("euro/b.bin: not found", result.stdout)
        # An entry past the end of its .big is refused by every way to read it.
        (game / "bigfile_EU_1.big").write_bytes(b"123")
        result = self.run_tool("find", game, "euro/a.bin")
        self.assertEqual(result.returncode, 1)
        self.assertIn("euro/a.bin: not found", result.stdout)

    def find_size(self, game, mods, path):
        result = self.run_tool("find", game, path, "-mods", mods)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        line = next(x for x in result.stdout.splitlines() if " bytes from " in x)
        return int(line.split(": ")[1].split()[0])

    def test_find_mod_with_its_own_top_folder(self):
        """'My mod/Euro/Bnk/...' as a zip gives it, in any case, loose or as a package."""
        path = "euro/bnk/vehicules/high/car.bnk"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11}})
        for number, folder in enumerate(("My mod", "Best v1.2/Files", "packages/on", "packages/on/My mod")):
            mods = self.dir / ("mods%d" % number)
            self.write_tree(mods, {folder + "/EURO/Bnk/VEHICULES/High/Car.BNK": table_bank(200)})
            if folder.startswith("packages"):
                self.assertEqual(self.find_size(game, mods, path), 11)  # not enabled
                (mods / "enabled.txt").write_bytes(b"\xEF\xBB\xBFon\r\n")
            self.assertEqual(self.find_size(game, mods, path), len(table_bank(200)), folder)
        # What the Finder adds to a zip, and folders too far down, are not mods.
        mods = self.dir / "junk"
        self.write_tree(mods, {"__MACOSX/My mod/" + path: table_bank(9), "a/b/c/d/" + path: table_bank(9)})
        self.assertEqual(self.find_size(game, mods, path), 11)

    def test_find_order_of_the_mods(self):
        """The file laid out like the game, then the mods by name, then the packages."""
        path = "euro/x.bin"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11}})
        mods = self.dir / "mods"
        self.write_tree(mods, {"packages/p/" + path: b"p" * 12, "enabled.txt": b"p\n"})
        self.assertEqual(self.find_size(game, mods, path), 12)
        self.write_tree(mods, {"b/" + path: b"b" * 13})
        self.assertEqual(self.find_size(game, mods, path), 13)
        self.write_tree(mods, {"A/" + path: b"a" * 14})
        self.assertEqual(self.find_size(game, mods, path), 14)
        self.write_tree(mods, {path: b"a" * 15})
        self.assertEqual(self.find_size(game, mods, path), 15)

    def test_find_damaged_mod_bank(self):
        """The next mod, or the game's own file, stands in for a bank that is no bank."""
        path = "euro/bnk/car.bnk"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11}})
        good = table_bank(500)
        console = good[:8] + b"BANK" + good[12:]
        huge = bytearray(good)
        struct.pack_into("<i", huge, 8 + 0x20, 0x7FFFFFFF)  # the number of files
        negative = bytearray(good)
        struct.pack_into("<i", negative, 0x50 + 4, -5)  # the size of the file in it
        for number, data in enumerate((b"", b"x", b"not a bank" * 50, good[:-1], good[:0x50], good[:0x48], console,
                                       bytes(huge), bytes(negative))):
            mods = self.dir / ("mods%d" % number)
            self.write_tree(mods, {path: data})
            self.assertEqual(self.find_size(game, mods, path), 11, number)
            self.write_tree(mods, {"packages/p/" + path: good, "enabled.txt": b"p"})
            self.assertEqual(self.find_size(game, mods, path), len(good), number)
        # Another kind of file is not judged by its name: an empty one may be meant.
        mods = self.dir / "other"
        self.write_tree(mods, {"euro/bnk/car.wav": b""})
        self.assertEqual(self.find_size(game, mods, "euro/bnk/car.wav"), 0)

    def test_find_says_what_is_not_used(self):
        path = "euro/bnk/car.bnk"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11}}, {"Physics.cpr": b"p"})
        mods = self.dir / "mods"
        self.write_tree(mods, {"car.bnk": b"x", "sub/mod.zip": b"x", "trainer.CT": b"x", "readme.txt": b"x",
                               "Physics.cpr": b"mod", "a\\b.bnk": b"x", "packages/off/" + path: b"x",
                               "Euro/Bnk/car.bnk": b"x", "Euro/Bnk/new.bnk": b"x"})
        result = self.run_tool("find", game, path, "Physics.cpr", "-mods", mods)
        log = result.stdout + result.stderr
        self.assertEqual(result.returncode, 0, log)
        self.assertIn("Physics.cpr: 3 bytes from", log)
        unused = [x.split("Mod file '")[1].split("'")[0] for x in log.splitlines() if "is not used" in x]
        self.assertEqual(sorted(Path(x).name for x in unused),
                         sorted(["car.bnk", "car.bnk", "mod.zip", "trainer.CT", "a\\b.bnk"]), log)
        self.assertIn("Mod package 'off' is not enabled", log)
        self.assertIn("'euro/bnk/new.bnk' is new", log)
        self.assertIn("1 file(s) replace one of the game's, 1 new", log)

    def test_find_mod_archive(self):
        """A bigfile pair in the mods folder: before the game, after the loose files of the mods."""
        path = "euro/x.bin"
        game = self.make_game({"bigfile_EU_1": {path: b"a" * 11, "euro/y.bin": b"a" * 12}}, {path: b"l" * 13})
        mods = self.dir / "mods"
        archive = mask(b"m" * 14)
        self.write_tree(mods, {"My mod/patch.big": archive,
                               "My mod/patch.map": make_map([(path_hash(path), 14, 0)])})
        self.assertEqual(self.find_size(game, mods, path), 14)
        self.assertEqual(self.find_size(game, mods, "euro/y.bin"), 12)
        self.write_tree(mods, {"Other/" + path: b"o" * 15})
        self.assertEqual(self.find_size(game, mods, path), 15)
        (mods / "Other" / path).unlink()
        (mods / "My mod/patch.map").write_bytes(b"not a map")
        self.assertEqual(self.find_size(game, mods, path), 13)

    def test_find_writes_nothing(self):
        game = self.make_game({"bigfile_EU_1": {"euro/a.bin": b"1" * 5}})
        before = {p: p.stat().st_mtime_ns for p in game.rglob("*")}
        self.assertEqual(self.run_tool("find", game, "euro/a.bin").returncode, 0)
        self.assertEqual(before, {p: p.stat().st_mtime_ns for p in game.rglob("*")})

    def test_usage(self):
        self.build(self.files())
        for args in ([], ["list"], ["nope", self.big], ["extract", self.big], ["extract", self.big, self.out],
                     ["extract", self.big, self.out, "-all", "-only", "x"], ["list", self.big, "-names"]):
            self.assertEqual(self.run_tool(*args).returncode, 2, args)
        self.assertFalse(self.out.exists())


class BankPackTest(unittest.TestCase):
    """otdu2_bnk_tool pack: every name keeps its own content."""

    def test_pack_keeps_names_and_content_together(self):
        tool = Path(TOOL).with_name(Path(TOOL).name.replace("big_tool", "bnk_tool"))
        if not tool.exists():
            self.skipTest("otdu2_bnk_tool is not built")
        # By name a.2db, a.3dd, b.2db; the tree in the bank groups by extension.
        files = {"a.2db": b"A" * 10, "a.3dd": b"B" * 20, "b.2db": b"C" * 30, "maps/c.2db": b"D" * 40}
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for name, data in files.items():
                (root / "in" / name).parent.mkdir(parents=True, exist_ok=True)
                (root / "in" / name).write_bytes(data)
            subprocess.run([tool, "pack", root / "in", root / "out.bnk"], check=True, capture_output=True)
            listing = subprocess.run([tool, "list", root / "out.bnk"], check=True, capture_output=True, text=True).stdout
        sizes = {}
        for line in listing.splitlines():
            words = line.split()
            if words and words[0].isdigit():
                sizes[words[-1].replace("\\", "/")] = int(words[-2])
        self.assertEqual(sizes, {name: len(data) for name, data in files.items()})


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    TOOL = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
