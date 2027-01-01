"""Black-box diagnostics on ephemeral loopback sockets with independent wire vectors."""

import socket
import struct
import subprocess
import sys
import time
from contextlib import ExitStack

BINARY = sys.argv[1]
BASE = [BINARY, "--probe-carlife"]


def ctrl(msg, body=b""):
    return struct.pack(">HHI", len(body), 0, msg) + body


def media(msg, body, timestamp=42):
    return struct.pack(">III", len(body), timestamp, msg) + body


HELLO = bytes.fromhex("00 04 00 00 00 01 80 01 08 04 10 01")
MATCH = ctrl(0x10002, b"\x08\x01")
INFO = ctrl(0x10004, b"\x22\x01A\x72\x01B\xa2\x01\x01C")
FEATURE = ctrl(0x10051)
STATS = ctrl(0x18027, b"\x0a\x00\x12\x030.2\x18\x01\x22\x04host\x28\x01\x30\x00\x38\x00")
HOST = ctrl(0x18003, b"\x22\x06HU_NBT\x72\x08AlpinaB3\xa2\x01\x07CarWith")
FEATURES = ctrl(0x18052, b"\x08\x01\x12\x1d\x0a\x19DISABLE_RESOLUTION_OPTION\x10\x01")
FORMAT = bytes.fromhex("08 80 0a 10 e0 03 18 3c")
INIT = ctrl(0x18007, FORMAT)
ACK = ctrl(0x10008, FORMAT)
START = ctrl(0x18009)
IDR = b"\x00\x00\x00\x01\x65\x88"


def receive(stream, count):
    data = bytearray()
    while len(data) < count:
        block = stream.recv(count - len(data))
        if not block:
            raise AssertionError("probe closed during a response")
        data.extend(block)
    return data


def expect(stream, expected):
    actual = receive(stream, len(expected))
    assert actual == expected, (actual.hex(), expected.hex())


def listen(stack):
    server = stack.enter_context(socket.socket())
    server.settimeout(5)
    server.bind(("127.0.0.1", 0))
    server.listen(1)
    return server


def heartbeat(video):
    length, stamp, msg = struct.unpack(">III", receive(video, 12))
    assert (length, msg) == (0, 0x20002)
    assert abs(stamp - int(time.time())) <= 3


def negotiate(cmd, reverse=False, wait_on=None):
    for single in MATCH:
        cmd.sendall(bytes([single]))
    expect(cmd, STATS)
    if wait_on is not None:
        heartbeat(wait_on)
    cmd.sendall(FEATURE + INFO if reverse else INFO + FEATURE)
    expect(cmd, (FEATURES + HOST if reverse else HOST + FEATURES) + INIT)


def start(cmd, reverse=False, wait_on=None):
    negotiate(cmd, reverse, wait_on)
    cmd.sendall(ACK)
    expect(cmd, START)


def exchange(case, cmd, video):
    expect(cmd, HELLO)
    if case == "silent":
        return
    if case == "early video":
        video.sendall(media(0x20001, IDR))
        return
    if case == "wrong video format":
        negotiate(cmd)
        cmd.sendall(ctrl(0x10008, FORMAT[:-1] + b"\x18"))
        return
    if case == "version only":
        cmd.sendall(MATCH)
        expect(cmd, STATS)
        cmd.shutdown(socket.SHUT_WR)
        return
    if case == "partial command":
        cmd.sendall(MATCH[:-1])
        cmd.shutdown(socket.SHUT_WR)
        return
    if case in BAD_COMMANDS:
        cmd.sendall(BAD_COMMANDS[case])
        return
    start(cmd, reverse=(case == "large IDR"), wait_on=video if case == "heartbeat before info" else None)
    if case in BAD_VIDEO:
        video.sendall(BAD_VIDEO[case])
        video.shutdown(socket.SHUT_WR)
    elif case == "handoff":
        cmd.sendall(ctrl(0x10021))
    elif case == "large IDR":
        cmd.shutdown(socket.SHUT_WR)
        # More than one recv(), with independent EOF on the command channel.
        video.sendall(media(0x20001, IDR + b"\x55" * 90000))
    elif case in ("heartbeat", "heartbeat before info"):
        if case == "heartbeat":
            heartbeat(video)
        video.sendall(media(0x20002, b"") + media(0x20001, IDR))
    elif case == "coalesced":
        video.sendall(media(0x20001, b"\x00\x00\x01\x67\x42", 0xFFFFFFFD) +
                      media(0x20001, b"\x00\x00\x01\x41\x80", 0xFFFFFFFE) +
                      media(0x20001, IDR, 2))
    elif case == "deadline":
        # A stream of non-granting control messages must not reset the budget.
        end = time.monotonic() + 2
        while time.monotonic() < end:
            try:
                cmd.sendall(ctrl(0x1001B) * 32)
            except OSError:
                break
    else:
        raise AssertionError(case)


BAD_COMMANDS = {
    "version rejected": ctrl(0x10002, b"\x08\x02"),
    "version echoed": ctrl(0x10002, HELLO[8:]),
    "wrong lane": ctrl(0x68008, b"\x08\x06"),
    "reserved": b"\x00\x00\x00\x01\x00\x01\x00\x02",
    "premature ack": ACK,
    "duplicate match": MATCH + MATCH,
    "duplicate info": MATCH + INFO + INFO,
    "bad info": MATCH + ctrl(0x10004, b"\x22\x01\xff"),
    "bad feature": MATCH + ctrl(0x10051, b"\x08\x01"),
    "protected feature": MATCH + ctrl(0x10051, b"\x08\x01\x12\x16\x0a\x12CONTENT_ENCRYPTION\x10\x01"),
    **{"protected " + str(code): ctrl(code) for code in (0x10049, 0x1004B, 0x1006A, 0x1006C, 0x1006E)},
}
BAD_VIDEO = {
    "invalid nal": media(0x20001, b"\x00\x00\x01\xe5\x80"),
    "invalid marker": media(0x20001, b"\x01\x02\x03\x65\x80"),
    "oversized": struct.pack(">III", 2000001, 0, 0x20001),
    "partial video": media(0x20001, IDR)[:-1],
    "wrong video lane": media(0x30006, IDR),
    "empty video": media(0x20001, b""),
    "no IDR": media(0x20001, b"\x00\x00\x01\x41\x88"),
    "stale IDR": media(0x20001, b"\x00\x00\x01\x41\x88", 4) + media(0x20001, IDR, 3),
}
POSITIVE = {"large IDR", "heartbeat", "heartbeat before info", "coalesced"}


def run(case):
    with ExitStack() as stack:
        command, picture = listen(stack), listen(stack)
        timeout = 200 if case in ("silent", "deadline") else 3000
        args = BASE + ["127.0.0.1", "--cmd-port", str(command.getsockname()[1]),
                       "--video-port", str(picture.getsockname()[1]), "--timeout-ms", str(timeout)]
        before = time.monotonic()
        proc = stack.enter_context(subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE))
        try:
            cmd = stack.enter_context(command.accept()[0])
            video = stack.enter_context(picture.accept()[0])
            cmd.settimeout(4)
            video.settimeout(4)
            exchange(case, cmd, video)
            out, err = proc.communicate(timeout=5)
        finally:
            if proc.poll() is None:
                proc.kill()
        assert proc.returncode == (0 if case in POSITIVE else 1), (case, proc.returncode, out, err)
        if case in POSITIVE:
            assert b"video_frames=1" in out and not err, (case, out, err)
        else:
            assert not out and err.startswith(b"Probe FAILED:"), (case, out, err)
        if case.startswith("protected"):
            assert b"encryption" in err, err
        if case in ("silent", "deadline"):
            assert b"timed out" in err and time.monotonic() - before < 1.8, err
        if case.startswith("partial"):
            assert b"truncated" in err, err


def main():
    invalid = [
        ["--cmd-port", "0"], ["--cmd-port", "65536"], ["--video-port", "-1"],
        ["--video-port", "12x"], ["--timeout-ms", "0"], ["--timeout-ms", "120001"],
        ["--timeout-ms", "9" * 100], ["--cmd-port", "8240"], ["--cmd-port"],
        ["--timeout-ms", "1", "--timeout-ms", "2"], ["127.0.0.1", "127.0.0.2"], ["--unknown"],
    ]
    for options in invalid:
        p = subprocess.run(BASE + options, capture_output=True, timeout=3, check=False)
        assert p.returncode == 2, (options, p.returncode, p.stderr)
    cases = (sorted(POSITIVE) + list(BAD_COMMANDS) + list(BAD_VIDEO) +
             ["silent", "early video", "wrong video format", "version only", "partial command",
              "handoff", "deadline"])
    for case in cases:
        run(case)
    print(f"Passed {len(cases)} synthetic TCP exchanges and {len(invalid)} CLI input checks")


if __name__ == "__main__":
    main()
