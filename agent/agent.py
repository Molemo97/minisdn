#!/usr/bin/env python3
"""Switch agent: listens on TCP, speaks a line-based protocol."""
import re
import socket
import subprocess

HOST, PORT = "127.0.0.1", 9000
BRIDGE = "s1"
SAFE_SPEC = re.compile(r"^[a-z0-9_=,:./]+$")


def run_ovs(args):
    result = subprocess.run(["ovs-ofctl"] + args, capture_output=True, text=True)
    return result.stdout + result.stderr


def handle(line):
    if line == "HELLO":
        return "ACK"
    if line.startswith("ADD_FLOW "):
        spec = line[len("ADD_FLOW "):]
        if not SAFE_SPEC.match(spec):
            return "ERR bad flow spec"
        out = run_ovs(["add-flow", BRIDGE, spec]).strip()
        return "OK" if out == "" else "ERR " + out.replace("\n", " ")
    return "ERR unknown command"


def main():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as srv:
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind((HOST, PORT))
        srv.listen()
        print(f"[agent] listening on {HOST}:{PORT}")
        while True:
            conn, addr = srv.accept()
            with conn, conn.makefile("rw") as f:
                for line in f:
                    line = line.strip()
                    print(f"[agent] received: {line!r}")
                    reply = handle(line)
                    f.write(reply + "\n")
                    f.flush()
                    print(f"[agent] replied: {reply!r}")


if __name__ == "__main__":
    main()
