#!/usr/bin/env python3
"""Compares what machines of one network game logged (native/checks/port.c, CHECK_NET=1): the first step at which their state differs, and in which
variables.

  net_compare.py PROGRAM A/net.bin B/net.bin [C/net.bin...]"""
import pathlib
import struct
import sys

import net_names


def read(path):
    data = pathlib.Path(path).read_bytes()
    count = struct.unpack_from('<Q', data)[0]
    numbers = struct.unpack_from(f'<{count}Q', data, 8)
    data = data[8 + 8 * count:]
    one = struct.Struct(f'<i{count}I')
    return numbers, {row[0]: row[1:] for row in one.iter_unpack(data[:len(data) // one.size * one.size])}


def main():
    names = {net_names.hash_of(name): name for name in net_names.names_of(pathlib.Path(sys.argv[1]))}
    read_all = [read(p) for p in sys.argv[2:]]
    kept, logs = [names[n] for n in read_all[0][0]], [log for _, log in read_all]
    bad = False
    for i, log in enumerate(logs[1:], 1):
        both = sorted(logs[0].keys() & log.keys())
        apart = [step for step in both if logs[0][step] != log[step]]
        print(f'{sys.argv[2 + i]}: {len(both)} steps compared, {len(apart)} apart')
        for step in apart[:3]:
            bad = True
            print(f'  step {step}:', *[kept[k] for k in range(len(kept)) if logs[0][step][k] != log[step][k]][:40])
    sys.exit(bad)


if __name__ == '__main__':
    main()
