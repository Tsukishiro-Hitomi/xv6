"""Run from the xv6 source directory on a fresh image with no other QEMU."""

import os
import select
import struct
import subprocess
import sys
from pathlib import Path


def snapshot():
    # bigcheck is blocked on console input, or the shell is at its prompt.
    with Path("fs.img").open("rb") as disk:
        disk.seek(1024)
        magic, size, data, count, _, _, inode, bitmap = struct.unpack("<8I", disk.read(32))
        if magic != 0x10203040:
            raise ValueError("bad xv6 superblock")
        disk.seek(bitmap * 1024)
        bits = disk.read((size + 7) // 8)
        disk.seek(inode * 1024)
        entries = disk.read(count * 64)
    used = {b for b in range(size - data, size) if bits[b // 8] & (1 << (b % 8))}
    live = {i for i in range(1, count) if struct.unpack_from("<H", entries, i * 64)[0]}
    return used, live


def receive(proc, suffix):
    output = bytearray()
    while not output.endswith(suffix):
        if not select.select([proc.stdout], [], [], 900)[0]:
            raise TimeoutError(output)
        chunk = os.read(proc.stdout.fileno(), 4096)
        if not chunk or b"panic:" in chunk:
            raise RuntimeError(output + chunk)
        output.extend(chunk)
        if output.endswith(b"$ ") and suffix != b"$ ":
            raise RuntimeError(output)
    return bytes(output)


def check(proc, n):
    before, old_inodes = snapshot()
    proc.stdin.write(f"bigcheck {n} pause\n".encode())
    proc.stdin.flush()
    receive(proc, b"verified, press Enter to unlink\n")
    during, new_inodes = snapshot()
    # 11 direct blocks, then 256 per index block, plus a double root past 267.
    indexes = (max(n - 11, 0) + 255) // 256 + int(n > 267)
    if not before <= during or len(during - before) != n + indexes:
        raise RuntimeError(f"{n}: incorrect allocation count")
    if not old_inodes < new_inodes or len(new_inodes - old_inodes) != 1:
        raise RuntimeError(f"{n}: expected one new inode")
    proc.stdin.write(b"\n")
    proc.stdin.flush()
    output = receive(proc, b"$ ")
    if f"bigcheck: PASS {n} blocks\n".encode() not in output:
        raise RuntimeError(output)
    if snapshot() != (before, old_inodes):
        raise RuntimeError(f"{n}: allocations differ after unlink")
    print(f"PASS  data={n}  index={indexes}  allocated={len(during-before)}"
          "  bitmap and inode usage restored", flush=True)


def main():
    cases = [int(s) for s in sys.argv[1:]] or [11, 12, 15, 267, 268, 523, 524, 3940]
    cmd = ["make", "-s", "CPUS=1", "QEMU=qemu-system-riscv64 -icount shift=0,sleep=off", "qemu"]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        try:
            receive(proc, b"$ ")
            for n in cases:
                check(proc, n)
        finally:
            if proc.poll() is None:
                proc.stdin.write(b"\x01x")
                proc.stdin.flush()
            proc.wait(timeout=15)


if __name__ == "__main__":
    main()
