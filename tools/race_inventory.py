#!/usr/bin/env python3
"""race_inventory.py - every offline competition of the game: licence tests, championship and cup races, duels.

Reads the game's own files (the big files, no game run needed) and prints Markdown tables for
docs/re/race_inventory_mac.md. With the logs of '-racetour' runs it also fills in how each race really went:

  opentdu2 -gm FREERIDE -racetour -licensewarp ...   (see the document for the full commands)
  uv run --no-project python tools/race_inventory.py "<game folder>" win=<log> [win=<log>] loss=<log> ...

Only the Python standard library and tools/x360/licence_dump.py are needed.
"""
import collections
import re
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent / "x360"))
from licence_dump import Xmb, decrypt_cpr, parse_ig2  # noqa: E402

MASK = (1 << 64) - 1
KEY = bytes([0xD7, 0xA8, 0xE2, 0xD4])
MODES = {0: "time attack", 1: "speedtrap", 3: "race", 10: "speed"}


class BigFiles:
    """The files of Euro/bnk inside bigfile_EU_1..5.big (docs/formats.md)."""

    def __init__(self, folder):
        self.folder = folder
        self.table = []
        for i in range(256):
            c = i << 56
            for _ in range(8):
                c = ((c << 1) ^ 0x0060034000F0D50B) & MASK if c >> 63 else (c << 1) & MASK
            self.table.append(c)
        self.index = {}
        for n in range(1, 6):
            path = folder / f"bigfile_EU_{n}.map"
            if path.exists():
                xmb = Xmb(path.read_bytes())
                root = xmb.row(0, xmb.root_type)
                for key, entry in zip(root["Hashcodes"], root["Files"]):
                    self.index[key & MASK] = (n, entry["BigfileOffset"] & 0xFFFFFFFF, entry["UncompressedSize"])

    def read(self, name):
        v = 0xFAC432B10CD5E44A
        for b in name.lower().encode():
            v = (((v << 8) & MASK) | b) ^ self.table[v >> 56]
        entry = self.index.get(((v >> 32) | (v << 32)) & MASK)
        if entry is None:
            path = self.folder / name
            return path.read_bytes() if path.exists() else None
        with open(self.folder / f"bigfile_EU_{entry[0]}.big", "rb") as f:
            f.seek(entry[1])
            data = f.read(entry[2])
        return bytes(b ^ KEY[i & 3] for i, b in enumerate(data))


def read_log(path, results):
    """The 'RaceTour:' lines of one run -> {race: how it ended}. Several threads write the log, so an 'ended' line can be
    broken: the next race of the tour only starts after the end of the one before."""
    race = None
    for line in Path(path).read_text(errors="replace").splitlines():
        m = re.search(r"RaceTour: (\S+) (started|NOT STARTED|ended: (.*))$", line)
        if m is None:
            if race and "RaceTour: done" in line:
                results[race] = "ended, log line broken"
            continue
        name = m[1].upper()
        if m[2] == "started":
            if race:
                results[race] = "ended, log line broken"
            results.setdefault(name, "cut off")
            race = name
        else:
            results[name] = re.sub(" +", " ", m[3]) if m[3] else "does not start"
            race = None


def main():
    big = BigFiles(Path(sys.argv[1]))
    runs = {"win": {}, "loss": {}}
    for argument in sys.argv[2:]:
        kind, path = argument.split("=", 1)
        read_log(path, runs[kind])

    db = Xmb(decrypt_cpr(big.read("euro/bnk/database/db_data.cpr")))
    text = Xmb(decrypt_cpr(big.read("euro/bnk/database/db_us.cpr")))
    root = text.row(0, text.root_type)
    names = {r["HashCode"]: r["Text"].encode("latin-1", "replace").decode("utf-8", "replace") for r in next(v for v in root.values() if isinstance(v, list))}

    groups = []  # (island, kind, name, [races], opponents)
    for row in db.root_array("DBLicense"):
        races = [row.get(f"_challengefile_{i}") for i in range(1, 9)]
        races = [r for r in races if r and r != "##"]
        kind = "licence" if not row["_isachampionship"] else "cup" if row["_vehiclecategory_1"] == 0 else "championship"
        bots = sum(1 for i in range(1, 8) if row.get(f"_bot_{i}"))
        groups.append([row["_island"], kind, names.get(row["_championshipname_hc"], "?"), races, bots])
    for row in db.root_array("DBEvent"):
        if row["_isvalid"] and row["_eventtype"] == 11:
            groups.append([None, "duel", row["_eventfile"], [row["_eventfile"]], 1])

    lines = collections.defaultdict(list)
    count = collections.Counter()
    with tempfile.TemporaryDirectory() as folder:
        for island, kind, name, races, bots in groups:
            for race in races:
                data = big.read(f"euro/bnk/ig2/{race.lower()}.ig2")
                if data is None:
                    lines[island or 0].append(f"| {kind} | {name} | {race} | NO FILE | | | | | |")
                    continue
                path = Path(folder) / "race.ig2"
                path.write_bytes(data)
                keys, gates = parse_ig2(path)[:2]
                if island is None:
                    island = keys["isla"]
                mode = MODES.get(keys["gmth"], str(keys["gmth"]))
                circuit = keys["lcpi"] == 0
                if mode == "race" and circuit and keys["nblp"] == 0:
                    mode = "eliminator"
                rule = {"time attack": f"target {keys['timG'] / 1000:.0f} s",
                        "speedtrap": f"{keys['CtDw'] / 1000:.0f} s",
                        "speed": f"{keys['SPPG']} points over {keys['tras'] * 0.0036:.0f} km/h in {keys['CtDw'] / 1000:.0f} s",
                        "eliminator": f"{keys['NbIA']} laps",
                        "race": f"{keys['nblp']} laps" if circuit else "point to point"}.get(mode, "")
                field = bots if kind != "licence" and mode in ("race", "speedtrap", "eliminator") else 0
                win, loss = (runs[k].get(race.upper(), "not run") for k in ("win", "loss"))
                lines[island].append(f"| {kind} | {name} | {race} | {mode} | {len(gates)} | {rule} | {field or ''} | {win} | {loss} |")
                count[island, kind, mode] += 1

    for island, title in ((0, "Ibiza"), (1, "Hawaii")):
        print(f"### {title}\n")
        print("| Kind | Type | Races |\n|---|---|---|")
        for (where, kind, mode), n in sorted(count.items()):
            if where == island:
                print(f"| {kind} | {mode} | {n} |")
        print("\n| Kind | Competition | Race | Type | Gates | Rule | Opponents | Run to win | Run to lose |")
        print("|---|---|---|---|---|---|---|---|---|")
        print("\n".join(lines[island]) + "\n")


if __name__ == "__main__":
    main()
