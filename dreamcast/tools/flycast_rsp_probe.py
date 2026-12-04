#!/usr/bin/env python3
"""Small GDB Remote Serial Protocol probe for the isolated Flycast instance."""
import argparse
import socket
import time


def recv_packet(sock, timeout=5):
    sock.settimeout(timeout)
    data = bytearray()
    while True:
        b = sock.recv(1)
        if not b:
            raise RuntimeError("Flycast closed the GDB connection")
        if b == b"$":
            break
    while True:
        b = sock.recv(1)
        if b == b"#":
            break
        data.extend(b)
    checksum = sock.recv(2)
    sock.sendall(b"+")
    return data.decode("ascii", "replace"), checksum.decode("ascii", "replace")


def request(sock, payload):
    wire = payload.encode("ascii")
    checksum = sum(wire) & 0xff
    sock.sendall(b"$" + wire + f"#{checksum:02x}".encode())
    ack = sock.recv(1)
    if ack not in (b"+", b"$"):
        raise RuntimeError(f"unexpected GDB ack {ack!r}")
    reply, _ = recv_packet(sock)
    return reply


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("host")
    parser.add_argument("--port", type=int, default=3263)
    parser.add_argument("--wait", type=int, default=20)
    args = parser.parse_args()
    deadline = time.time() + args.wait
    last_error = None
    while time.time() < deadline:
        try:
            sock = socket.create_connection((args.host, args.port), timeout=1)
            break
        except OSError as error:
            last_error = error
            time.sleep(0.25)
    else:
        raise SystemExit(f"cannot connect to Flycast GDB at {args.host}:{args.port}: {last_error}")
    with sock:
        print("qSupported:", request(sock, "qSupported:multiprocess+;swbreak+;hwbreak+"))
        print("stop:", request(sock, "?"))
        print("pc (p10):", request(sock, "p10"))
        print("registers (g):", request(sock, "g"))


if __name__ == "__main__":
    main()
