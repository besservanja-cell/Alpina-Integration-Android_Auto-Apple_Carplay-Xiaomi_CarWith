"""Run one deterministic wire/Protobuf corpus through both real implementations."""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def cases():
    # 1..6 CarLife lanes, 7..14 Protobuf fixtures, 15 synthetic ICCOA.
    payloads = {
        15: struct.pack(">HBBHHI", 0x4943, 1, 0, 0x101, 0, 4) + bytes(4),
        7: bytes.fromhex("08 04 10 01"),
        8: bytes.fromhex("08 80 0a 10 e0 03 18 3c"),
        9: bytes.fromhex("22 01 41 72 01 42 a2 01 01 43"),
        10: bytes.fromhex("08 01 10 04"),
        11: bytes.fromhex("08 a8 05 10 f0 01"),
        12: bytes.fromhex("08 06"),
        13: bytes.fromhex("08 c4 d8 02 10 0c 18 02"),
        14: b"\x08\x01\x12\x1d\x0a\x19DISABLE_RESOLUTION_OPTION\x10\x01",
    }
    for lane, code, body in [(1, 0x18001, payloads[7]), (2, 0x20001, b"\0\0\1\x65\x80"),
                              (3, 0x30006, b"\0\1"), (4, 0x40003, b"\2\3"),
                              (5, 0x58001, b"\4\5"), (6, 0x68008, payloads[12])]:
        header = (struct.pack(">HHI", len(body), 0, code) if lane in (1, 6)
                  else struct.pack(">III", len(body), 0xFEDCBA98, code))
        payloads[lane] = header + body

    for kind, data in sorted(payloads.items()):
        yield kind, data
        for i in range(len(data)):
            yield kind, data[:i]
            for bit in range(8):
                yield kind, data[:i] + bytes([data[i] ^ (1 << bit)]) + data[i + 1:]
        if kind <= 6:
            yield kind, data + data
            wrong_lane = {1: 6, 6: 1, 2: 3, 3: 2, 4: 2, 5: 2}
            yield wrong_lane[kind], data
        elif kind < 15:
            for tail in [b"\x28\x01", b"\x29" + bytes(8), b"\x2a\x02xy", b"\x2d" + bytes(4),
                         b"\x28" + b"\xff" * 9 + b"\x02", b"\x2a\x04\xff", b"\x28\x01" * 128]:
                yield kind, data + tail


def check(cpp):
    corpus = list(cases())
    stdin = "".join(" ".join(map(str, (k, len(d), *d))) + "\n" for k, d in corpus)
    lines = subprocess.run([cpp], input=stdin, capture_output=True, text=True,
                           timeout=10, check=True).stdout.splitlines()
    if len(lines) != len(corpus):
        raise ValueError("missing C++ test results")
    rows = []
    for (kind, data), line in zip(corpus, lines):
        code, *result = map(int, line.split())
        rows.append(dict(kind=kind, data=list(data), status=code, result=result))

    # Keep normal package capabilities unchanged. Only numeric test data and
    # fixed JSON field names enter the temporary source literal.
    with tempfile.TemporaryDirectory() as tmp:
        dest = Path(tmp)
        for src in [ROOT / "workspace.blood", ROOT / "package.lock", *ROOT.glob("packages/*/*.blood")]:
            dst = dest / src.relative_to(ROOT)
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)
        source = (HERE / "codec_cases.blood.in").read_text(encoding="utf-8")
        encoded = json.dumps(rows, separators=(",", ":"))
        source += '\npriv fn case_json() -> str { ' + json.dumps(encoded) + ' }\n'
        (dest / "packages/proto_carwith/codec_cases_tests.blood").write_text(source, encoding="utf-8")
        command = ["blood", "--frozen", "test", "-k", "differential CarWith corpus"]
        test = subprocess.run(command, cwd=dest, env=dict(os.environ, BLOOD_NO_VERDICT_CACHE="1"),
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=120)
        if test.returncode or "executed=1 passed=1 " not in test.stdout:
            raise RuntimeError(test.stdout[:4000])
    print(f"{len(rows)} shared wire and Protobuf cases agree across Blood and C++98")


if __name__ == "__main__":
    check(sys.argv[1])
