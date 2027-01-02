#!/usr/bin/env python3
"""LZO1X decompressor (minilzo transliteration) + Metin2 .eix index reader.
import struct
import sys

M = 0xFFFFFFFF
DELTA = 0x9E3779B9
EIX_KEY = [2609793303, 3836138094, 1599375205, 4195366414]


def tea_decrypt_block(y, z, key):
    s = (DELTA * 32) & M
    for _ in range(32):
        z = (z - (((((y << 4) ^ (y >> 5)) + y) & M) ^ ((s + key[(s >> 11) & 3]) & M))) & M
        s = (s - DELTA) & M
        y = (y - (((((z << 4) ^ (z >> 5)) + z) & M) ^ ((s + key[s & 3]) & M))) & M
    return y, z


def tea_decrypt(data, key):
    out = bytearray()
    for i in range(0, len(data) - 7, 8):
        a, b = struct.unpack_from("<II", data, i)
        y, z = tea_decrypt_block(a, b, key)
        out += struct.pack("<II", y, z)
    return bytes(out)


def lzo1x_decompress(src):
    out = bytearray()
    ip = 0
    n = len(src)

    def byte():
        nonlocal ip
        if ip >= n:
            raise ValueError("unexpected end of stream")
        b = src[ip]
        ip += 1
        return b

    def literals(cnt):
        nonlocal ip
        if ip + cnt > n:
            raise ValueError("literal overrun")
        out.extend(src[ip:ip + cnt])
        ip += cnt

    def match(dist, cnt):
        start = len(out) - dist
        if start < 0:
            raise ValueError("bad offset %d at out %d" % (dist, len(out)))
        if dist == 1:
            b = out[-1]
            out.extend(bytes([b]) * cnt)
            return
        for _ in range(cnt):
            out.append(out[start])
            start += 1

    if n == 0:
        return bytes(out)

    t = 0
    state = "start"
    while True:
        if state == "start":
            b = byte()
            if b > 17:
                t = b - 17
                if t < 4:
                    literals(t)
                    t = byte()
                    state = "match"
                    continue
                literals(t)
                state = "first_literal_run"
                continue
            ip -= 1
            state = "top"
            continue

        if state == "top":
            t = byte()
            if t >= 16:
                state = "match"
                continue
            if t == 0:
                while True:
                    b = byte()
                    if b:
                        break
                    t += 255
                t += 15 + b
            literals(t + 3)
            state = "first_literal_run"
            continue

        if state == "first_literal_run":
            t = byte()
            if t >= 16:
                state = "match"
                continue
            dist = 0x801 + (t >> 2) + (byte() << 2)
            match(dist, 3)
            state = "match_done"
            continue

        if state == "match":
            if t >= 64:
                dist = 1 + ((t >> 2) & 7) + (byte() << 3)
                cnt = (t >> 5) + 1
                match(dist, cnt)
                state = "match_done"
                continue
            if t >= 32:
                cnt = t & 31
                if cnt == 0:
                    while True:
                        b = byte()
                        if b:
                            break
                        cnt += 255
                    cnt += 31 + b
                dist = 1 + (src[ip] >> 2) + (src[ip + 1] << 6)
                ip += 2
                match(dist, cnt + 2)
                state = "match_done"
                continue
            if t >= 16:
                dist = (t & 8) << 11
                cnt = t & 7
                if cnt == 0:
                    while True:
                        b = byte()
                        if b:
                            break
                        cnt += 255
                    cnt += 7 + b
                dist += (src[ip] >> 2) + (src[ip + 1] << 6)
                ip += 2
                if dist == 0:
                    return bytes(out)  # end of stream
                dist += 0x4000
                match(dist, cnt + 2)
                state = "match_done"
                continue
            dist = 1 + (t >> 2) + (byte() << 2)
            match(dist, 2)
            state = "match_done"
            continue

        if state == "match_done":
            t = src[ip - 2] & 3
            if t == 0:
                state = "top"
                continue
            literals(t)
            t = byte()
            state = "match"
            continue

        raise AssertionError(state)


def read_index(path, verbose=True):
    data = open(path, "rb").read()
    fourcc, enc, comp, real = struct.unpack_from("<IIII", data, 0)
    if verbose:
        print("header %08x enc=%d comp=%d real=%d file=%d" % (fourcc, enc, comp, real, len(data)))
    if fourcc != 0x5A4F434D:
        print("not MCOZ")
        return []
    block = data[16:16 + enc]
    plain = tea_decrypt(block, EIX_KEY) if enc else block
    if plain[:4] != b"MCOZ":
        print("plain does not start with MCOZ:", plain[:8].hex())
    raw = lzo1x_decompress(plain[4:4 + comp])
    if verbose:
        print("decompressed %d (expected %d)" % (len(raw), real))
    f2, ver, count = struct.unpack_from("<III", raw, 0)
    if verbose:
        print("inner %08x version=%d count=%d" % (f2, ver, count))
    rec = 4 + 161 + 4 + 4 + 4 + 4 + 4 + 1
    rec = (rec + 3) // 4 * 4
    names = []
    for i in range(count):
        base = 12 + i * rec
        if base + rec > len(raw):
            break
        name = raw[base + 4: base + 4 + 161].split(b"\0")[0].decode("latin-1")
        names.append(name)
    return names


if __name__ == "__main__":
    names = read_index(sys.argv[1])
    print("entries", len(names))
    ui = [x for x in names if "/ui/" in x.lower() or x.lower().startswith("ui/")]
    print("ui entries", len(ui))
    for x in ui[:30]:
        print("   ", x)
    print("loginwindow:", [x for x in names if "loginwindow" in x.lower()][:10])
    print("sample:", names[:15])
