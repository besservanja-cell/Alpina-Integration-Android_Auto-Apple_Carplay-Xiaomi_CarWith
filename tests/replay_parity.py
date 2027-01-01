"""Exercise both real CLIs against the same v1 tapes. No display or hardware needed."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ORIGINAL = json.loads((ROOT / "packages/nbt_sim/examples/oem.json").read_text(encoding="utf-8"))


def check(sim, nbt):
    count = 0
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "sample.json"

        def run(data, valid=False, pretty=False):
            nonlocal count
            if isinstance(data, bytes):
                path.write_bytes(data)
            else:
                path.write_text(json.dumps(data, indent=2 if pretty else None,
                                           separators=None if pretty else (",", ":")), encoding="utf-8")
            for argv in ([sim, "--replay", path, "--headless"], [nbt, "--replay", path]):
                p = subprocess.run(argv, capture_output=True, text=True, timeout=10)
                if p.returncode != (0 if valid else 1) or (valid and "Replay OK" not in p.stdout):
                    raise AssertionError((count, argv, p.returncode, p.stdout[-180:], p.stderr[-180:]))
            count += 1

        run(ORIGINAL, True)
        run(ORIGINAL, True, pretty=True)
        # Timers, phase and all counters must be recomputed. No input or hold
        # may be inferred from the *expected* result at its checkpoint.
        for field, value in ORIGINAL["events"][3].items():
            changed = copy.deepcopy(ORIGINAL)
            changed["events"][3][field] = (not value if isinstance(value, bool)
                                           else value + 100 if isinstance(value, int) else "unknown")
            run(changed)
        for case in ([], ORIGINAL["events"][:-1], ORIGINAL["events"] * 2):
            run({"version": 1, "events": case})
        run({"version": 2, "events": ORIGINAL["events"]})
        for index, time in [(1, 2009), (2, 3011), (5, 0), (-1, 86400001)]:
            changed = copy.deepcopy(ORIGINAL)
            changed["events"][index]["ms"] = time
            run(changed)
        # Same-millisecond override before encoder readiness.
        tape = copy.deepcopy(ORIGINAL)
        rows = tape["events"]
        before = dict(rows[1], event="Warning", warning=True, ms=rows[2]["ms"])
        ready = dict(rows[2], warning=True, state="Backgrounded", video=False, audio=False)
        tape["events"] = rows[:2] + [before, ready, dict(ready, event="End")]
        run(tape, True)
        # A single-line, source-switching recording checks escaped Unicode.
        idle = dict(rows[-1], ms=0, frames=0, packets=0, samples=0, transport="BT → Wi-Fi")
        run({"version": 1, "events": [dict(idle, event="Transport"), idle]}, True)
        # Both implementations accept precisely the same schema, including
        # favorite-button payloads, and reject ambiguous same-tick ownership.
        run(dict(ORIGINAL, other=1))
        idle["transport"] = "USB"
        run({"version": 1, "events": [dict(idle, other=1)]})
        run({"version": 1, "events": [idle]}, True)
        for arg in [None, 0, "6", [], True, -1, {"button": "6"}, {"button": 256}, {"button": 6, "x": 1}]:
            run({"version": 1, "events": [dict(idle, event={"FavoriteShort": arg}), idle]})
        for button in (0, 1, 6, 8, 9, 255):
            for name in ("FavoriteShort", "FavoriteLong"):
                pressed = dict(idle, event={name: {"button": button}})
                if button == 6:
                    pressed["state"] = "Discovering"
                run({"version": 1, "events": [pressed, dict(pressed, event="End")]}, True)

        media = dict(idle, event="Media")
        found = dict(rows[1], ms=2500)
        ready = dict(rows[2], ms=3500)
        launch = [media, media, dict(media, ms=750), dict(rows[0], event="Media", ms=1500), found, ready]
        run({"version": 1, "events": launch + [dict(ready, event="End")]}, True)
        run({"version": 1, "events": [media, dict(media, ms=751), dict(media, ms=1501),
                                     dict(idle, ms=1501)]}, True)
        run({"version": 1, "events": [media, media, dict(media, ms=750), dict(media, ms=1501),
                                     dict(idle, ms=1501)]}, True)

        # Long press while streaming, MENU, rejected old binding and explicit resume.
        def favorite(name, n):
            return {name: {"button": n}}

        def press(n):
            return favorite("FavoriteShort", n)

        for new_key in (0, 1, 4, 7, 8, 9, 255):
            picked = new_key if 1 <= new_key <= 7 else 6
            ignored = 6 if picked != 6 else 8
            bind = dict(ready, ms=3501, event=favorite("FavoriteLong", new_key))
            menu = dict(ready, ms=3502, event="Menu", menu=True, video=False, audio=False,
                        state="Backgrounded")
            resume = dict(ready, ms=3504, event=press(picked))
            tape = launch + [bind, menu, dict(menu, ms=3503, event=press(ignored)), resume,
                             dict(ready, event="End", ms=3505)]
            run({"version": 1, "events": tape}, True)
            tape[-2]["ms"] = tape[-3]["ms"] = menu["ms"]
            run({"version": 1, "events": tape})

        # A MENU edge before Ready cancels the outstanding request. Even a
        # long BACK during the handshake cannot grant ownership again.
        cancelled = dict(found, ms=3000, event="Menu", menu=True)
        background = dict(ready, state="Backgrounded", menu=True, video=False, audio=False)
        run({"version": 1, "events": launch[:-1] + [cancelled, dict(cancelled, ms=3100, event="BackLong"),
                                                     background, dict(background, event="End")]}, True)
        # Duplicate and escaped duplicate keys, BOM, invalid UTF-8 and syntax.
        raw = json.dumps({"version": 1, "events": [idle]}, separators=(",", ":"))
        for malformed in [b"\xef\xbb\xbf" + raw.encode(), b"\xff", raw[:-1].encode(),
                          raw.replace('"ms":', '"ms":0,"ms":').encode(),
                          raw.replace('"ms":', '"m\\u0073":0,"ms":').encode(),
                          raw.replace('"version":', '"version":1,"version":').encode(),
                          raw.replace('"ms":0', '"ms":18446744073709551616').encode()]:
            run(malformed)
    print(f"{count} replay cases agree across Blood and C++98")


if __name__ == "__main__":
    check(*sys.argv[1:])
