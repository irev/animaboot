#!/usr/bin/env python3
"""Connect to a QEMU QMP socket and save a PNG frame of the guest display.

Usage: screendump.py <qmp-socket> <output.png> <delay> [min-bytes] [timeout]

With no min-bytes (or 0): wait <delay> seconds, grab one frame, done.

With a min-bytes threshold: wait <delay> seconds, then grab a frame every few
seconds until the PNG is at least <min-bytes> (the menu has drawn; an early
boot frame compresses much smaller) or <timeout> seconds pass. The last frame
is always kept; exit is non-zero if the threshold was never reached. This makes
the check robust to how long the guest takes to boot, e.g. under TCG in CI.
"""

import json
import os
import socket
import sys
import time


def connect(path, timeout=30.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            s.connect(path)
            return s
        except OSError:
            time.sleep(0.2)
    raise SystemExit("screendump: QMP socket never appeared at %s" % path)


def send(stream, command, **arguments):
    message = {"execute": command}
    if arguments:
        message["arguments"] = arguments
    stream.write(json.dumps(message) + "\r\n")
    stream.flush()
    while True:  # skip asynchronous events, return the reply to this command
        line = stream.readline()
        if not line:
            raise SystemExit("screendump: QMP closed while waiting for %s" % command)
        reply = json.loads(line)
        if "error" in reply:
            raise SystemExit("screendump: %s failed: %s" % (command, reply["error"]))
        if "return" in reply:
            return reply["return"]


def grab(stream, output):
    send(stream, "screendump", filename=output, format="png")
    return os.path.getsize(output) if os.path.exists(output) else 0


def main():
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)

    qmp_path = sys.argv[1]
    output = os.path.abspath(sys.argv[2])
    delay = float(sys.argv[3])
    min_bytes = int(sys.argv[4]) if len(sys.argv) > 4 else 0
    poll_timeout = float(sys.argv[5]) if len(sys.argv) > 5 else 600.0

    conn = connect(qmp_path)
    stream = conn.makefile("rw", encoding="utf-8", newline="")

    stream.readline()  # the QMP greeting
    send(stream, "qmp_capabilities")

    time.sleep(delay)

    size = grab(stream, output)

    if min_bytes > 0:
        deadline = time.time() + poll_timeout
        while size < min_bytes and time.time() < deadline:
            time.sleep(5)
            size = grab(stream, output)

    send(stream, "quit")

    print("screendump: wrote %s (%d bytes)" % (output, size))

    if min_bytes > 0 and size < min_bytes:
        raise SystemExit(
            "screendump: menu never reached %d bytes (last frame %d); boot too slow or stuck"
            % (min_bytes, size))


if __name__ == "__main__":
    main()
