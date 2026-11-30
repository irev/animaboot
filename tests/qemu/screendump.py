#!/usr/bin/env python3
"""Connect to a QEMU QMP socket, wait for the menu to render, and save one PNG
frame of the guest display. Used by run.sh --screenshot for automated checks.

Usage: screendump.py <qmp-unix-socket> <output.png> <delay-seconds>
"""

import json
import os
import socket
import sys
import time


def connect(path, timeout=20.0):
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
    # Read lines until the reply to this command (skip asynchronous events).
    while True:
        line = stream.readline()
        if not line:
            raise SystemExit("screendump: QMP closed while waiting for %s" % command)
        reply = json.loads(line)
        if "error" in reply:
            raise SystemExit("screendump: %s failed: %s" % (command, reply["error"]))
        if "return" in reply:
            return reply["return"]


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)

    qmp_path, output, delay = sys.argv[1], os.path.abspath(sys.argv[2]), float(sys.argv[3])

    conn = connect(qmp_path)
    stream = conn.makefile("rw", encoding="utf-8", newline="")

    stream.readline()  # the QMP greeting
    send(stream, "qmp_capabilities")

    # Give OVMF and AnimaBoot time to boot and draw the first menu frame.
    time.sleep(delay)

    send(stream, "screendump", filename=output, format="png")
    send(stream, "quit")

    if not os.path.exists(output) or os.path.getsize(output) == 0:
        raise SystemExit("screendump: no image written to %s" % output)

    print("screendump: wrote %s (%d bytes)" % (output, os.path.getsize(output)))


if __name__ == "__main__":
    main()
