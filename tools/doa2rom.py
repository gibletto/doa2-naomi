"""Decrypt Dead or Alive 2's programs from the ROM set: build/orig/main_{m,o,a}.bin and loader_*.bin.

usage: doa2rom.py [ROMSET.7z] [OUTDIR]     (default roms/doa2m.7z, build/orig)

The three sets' IC22s (doa2m, doa2 = o, doa2a = a) are read straight out of the 7z (7-Zip, `7z e
-so`); nothing is unpacked to disk. IC22's header loads the loader (plain) to 0DE00000. The loader
walks its table of 16 blocks at 0DE10460, {encrypted length, IC22 offset, length, sub-key}, and
reads each through the cart's 315-5881 at its offset; the blocks laid end to end from 0C020000 are
the program. Blocks 0-7 are only encrypted, 8-15 also compressed. Each file is checked by SHA-1.
nla6149.h is the I/O controller's program, which libam holds as a table (src/lib/libam/nlasrvdt.c), and
nla6149id.h the ID that controller answers with and boot_text.h the boot ROM's copyright text (nlam.c), all cut
from doa2m's as the bytes of a C array.

The 315-5881 is a stream cipher in counter mode around two 4-round Feistel networks, and its
streams may be compressed line by line with fixed prefix-code trees. This is a Python port of the
algorithm in MAME's src/mame/sega/315-5881_crypt.cpp (BSD-3-Clause; copyright-holders Andreas
Naive, Olivier Galibert, David Haywood), whose s-boxes, key schedules and trees are the tables below.
"""
import hashlib
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
GAME_KEY = 0x0008AD01  # the cart's (PIC 841-0003), the same for the three sets
PROGRAM = 0x0C020000
# what is cut from doa2m's program: address, size
CUTS = {"nla6149.h": (0x0C215C08, 0x1FF0),  # the 315-6149's program
        "nla6149id.h": (0x0C215278, 60),  # its ID
        "boot_text.h": (0x0C2152B4, 113)}  # the boot ROM's copyright text, as libam has it
LOADER_TABLE = 0x10460  # in the loader: the program's 16 blocks
SETS = {  # set: (member of the 7z, IC22's SHA-1, the program's, the loader's)
    "m": ("doa2verm.ic22", "225cd3e5dd5f21facf0a1d5e66fa17db8497573d",
          "d40d11baf5f7bfcce6a02898612065b06faaee93", "20b6b2688466b75d1db77a445e703e5468d10887"),
    "o": ("doa2/epr-22207.ic22", "e2c8b99ef4041ecfa90cb534b160f4ca741e0bf5",
          "6bdfbb9ed22f20800648420270acd1796d32add4", "7039d5ea577a10dbc5a866f5e1d490746ba9efa0"),
    "a": ("doa2a/epr-22121a.ic22", "0e33383e7ab9a721dab4708b063598f2e9c9f2e7",
          "22b9de7ca85e12b7663930f966d97b35b04eaad0", "278195341706a2e23e6e30c3d507e621bb2d9807"),
}

# Each s-box: 64 two-bit outputs ('x' unknown, read as 3 as MAME's 255 is), the six input bits
# (-1: key only) and where its two output bits go.
FN1_SBOXES = (
    (
        ("0322131232121231322021300323212023112211102330211111303210120313", (3, 4, 5, 7, -1, -1), (0, 4)),
        ("2220330122323022110332020101231101331331232000220313032203031102", (0, 1, 2, 5, 6, 7), (1, 6)),
        ("0130311112313023320211211310020113100323203300001233203210002233", (0, 2, 5, 6, 7, -1), (2, 3)),
        ("3212123203223133023033211120220113300303021321000112010001332033", (1, 2, 3, 4, 6, 7), (5, 7)),
    ),
    (
        ("3312002221213113300303321132321323013201213122333122031221303013", (0, 1, 3, 4, 5, 7), (0, 4)),
        ("2010032033121302020002313112303030200221023313101330013102032101", (0, 1, 3, 4, 6, -1), (1, 5)),
        ("2223110133112220032330212230130032032010012233022131111203100232", (1, 2, 5, 6, 7, 6), (2, 7)),
        ("0133313310202003121312322013033300021123223112020213113311302300", (2, 3, 4, 5, 6, 7), (3, 6)),
    ),
    (
        ("0010100320030102030020322132211200030110021031222031301221110231", (1, 2, 3, 4, 5, 7), (0, 5)),
        ("1210311200232313203223111103200110013123002330100230120133312021", (0, 2, 4, 5, 6, 7), (1, 6)),
        ("03021200110031100300233231200230xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", (0, 2, 4, 6, 7, -1), (2, 3)),
        ("0010010233033230222032031003300022102032003133002112101103120203", (0, 1, 2, 3, 6, -1), (4, 7)),
    ),
    (
        ("0333332001202222110221323201232132231010020121231211221013232031", (0, 1, 3, 4, 5, 6), (0, 5)),
        ("0300203111222131221322330310320130201021331220233230113302130223", (0, 1, 2, 3, 5, 7), (1, 7)),
        ("0123333120232101221203201101313131001000012211331233323022133020", (2, 3, 4, 5, 6, 7), (2, 3)),
        ("0211320310103211220310122233000012102122232301300130011010000201", (0, 1, 2, 4, 6, 7), (4, 6)),
    ),
)
FN2_SBOXES = (
    (
        ("3301010003001312033321011122232221331311001202211231213122013022", (1, 3, 4, 5, 6, 7), (0, 7)),
        ("0130112320032131330010030332320132322131110332211202011010112030", (0, 3, 5, 6, 5, 0), (1, 2)),
        ("0221012120123301311212133233210101020113203211132302302213011222", (0, 2, 3, 4, 7, -1), (3, 4)),
        ("2313201200333331202123020103021023013032312031120300202122321231", (1, 2, 5, 6, -1, -1), (5, 6)),
    ),
    (
        ("2313103332332003230311231122010021012012031123120201301022303230", (0, 1, 4, 5, 6, 7), (0, 7)),
        ("0220220323213233110030211332320112301030310212032312203230012333", (0, 2, 3, 6, 7, -1), (1, 5)),
        ("1030012100100023220201302013230112221303011032332003121332102123", (2, 3, 4, 6, 7, 2), (2, 3)),
        ("2313112331101023210022010222021031231302101001223231321120213310", (1, 2, 3, 4, 5, 6), (4, 6)),
    ),
    (
        ("0301300210132220333022030023032133030233111022113031202000321100", (1, 4, 5, 6, 7, 5), (0, 5)),
        ("0301303132223032212203220021132323312012210000231203131232103002", (0, 2, 3, 4, 6, 7), (1, 7)),
        ("22030310112323100032202313203313xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", (1, 2, 4, 7, 2, -1), (2, 4)),
        ("0231311001302133202112330002023033332332301023320131012330203033", (0, 1, 2, 3, 5, 7), (3, 6)),
    ),
    (
        ("0110010233012302103320300210101303312030132033130233211221212011", (0, 1, 2, 4, 7, -1), (0, 5)),
        ("2002302331112110021003100330101202020123211033333310300203202201", (0, 1, 3, 5, 6, -1), (1, 3)),
        ("0112131100311120320112333030020332003231230320122202012231221111", (0, 2, 3, 4, 5, 7), (2, 7)),
        ("0120330321330311323230003022322322312312030231003212121310233132", (2, 3, 4, 5, 6, 7), (4, 6)),
    ),
)
FN1_GAME_KEY = [(1, 29), (1, 71), (2, 4), (2, 54), (3, 8), (4, 56), (4, 73), (5, 11), (6, 51), (7, 92), (8, 89), (9, 9), (9, 39), (9, 58), (10, 90), (11, 6), (12, 64), (13, 49), (14, 44), (15, 40), (16, 69), (17, 15), (18, 23), (18, 43), (19, 82), (20, 81), (21, 32), (22, 5), (23, 66), (24, 13), (24, 45), (25, 12), (25, 35), (26, 61), (27, 10), (27, 59), (28, 25), (29, 86)]
FN2_GAME_KEY = [(0, 0), (1, 3), (2, 11), (3, 20), (4, 22), (5, 23), (6, 29), (7, 38), (8, 39), (9, 55), (9, 86), (9, 87), (10, 50), (11, 57), (12, 59), (13, 61), (14, 63), (15, 67), (16, 72), (17, 83), (18, 88), (19, 94), (20, 35), (21, 17), (22, 6), (23, 85), (24, 16), (25, 25), (26, 92), (27, 47), (28, 28), (29, 90)]
FN1_SEQUENCE_KEY = [(0, 52), (1, 34), (2, 17), (3, 36), (4, 84), (4, 88), (5, 57), (6, 48), (6, 68), (7, 76), (8, 83), (9, 30), (10, 22), (10, 41), (11, 38), (12, 55), (13, 74), (14, 19), (14, 80), (15, 26)]
FN2_SEQUENCE_KEY = (77, 34, 8, 42, 36, 27, 69, 66, 13, 9, 79, 31, 49, 7, 24, 64)
FN2_MIDDLE_RESULT = (1, 10, 44, 68, 74, 78, 81, 95, 2, 4, 30, 40, 41, 51, 53, 58)
TREES = (
    (bytes.fromhex("01100f05c413870acc81ce0c860e84c211c1c3cf15c8cdffffffffffffffffff"),
     bytes.fromhex("c70203048006070809c90b0d828385c012c6c51416cacbffffffffffffffffff")),
    (bytes.fromhex("028005048110158209830b0c0ddc0fde1ccfc5dd86168718191adacac91eceff"),
     bytes.fromhex("0117030a080607c2d9c4d8c80e84cb8511121314cd1bdbc7c0c11ddfc3c6ccff")),
    (bytes.fromhex("c680030b0507820815dcdd0cd9c2141085861816c5c4c8c9c0ccffffffffffff"),
     bytes.fromhex("01021204810683c3090a84110d0e0f19cac113d8dadb17decdcbffffffffffff")),
    (bytes.fromhex("01800d0405158308d9100b0c840ec01412cb13cac8c2ffffffffffffffffffff"),
     bytes.fromhex("c5020307810682cc090ac911c40f85d8dadbc3dcddc1ffffffffffffffffffff")),
    (bytes.fromhex("0180060c0581d88409dc0b0f0d0e10db11caffffffffffffffffffffffffffff"),
     bytes.fromhex("c4020304cb0a0708d982c883c0c1dac2c9c3ffffffffffffffffffffffffffff")),
    (bytes.fromhex("0102060a830b07080982d80cd9daffffffffffffffffffffffffffffffffffff"),
     bytes.fromhex("c38003040581cac8dbc9c0c10dc2ffffffffffffffffffffffffffffffffffff")),
    (bytes.fromhex("01020304810708d8dad9ffffffffffffffffffffffffffffffffffffffffffff"),
     bytes.fromhex("c28005c9c80682c009c1ffffffffffffffffffffffffffffffffffffffffffff")),
    (bytes.fromhex("018004c8c0d9ffffffffffffffffffffffffffffffffffffffffffffffffffff"),
     bytes.fromhex("c102038105d8ffffffffffffffffffffffffffffffffffffffffffffffffffff")),
    (bytes.fromhex("01d8ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"),
     bytes.fromhex("c080ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")),
)


def _boxes(rounds):
    return [[(np.array([3 if c == "x" else int(c) for c in t], np.uint32), i, o) for t, i, o in r]
            for r in rounds]


FN1, FN2 = _boxes(FN1_SBOXES), _boxes(FN2_SBOXES)


def _bitswap(order):
    """MAME's bitswap<16>(x, order...) for every x: bit 15-k of the result is x's bit order[k]"""
    x, out = np.arange(65536, dtype=np.uint32), np.zeros(65536, np.uint32)
    for k, b in enumerate(order):
        out |= ((x >> b) & 1) << (15 - k)
    return out


SWAP_COUNTER = _bitswap((5, 12, 14, 13, 9, 3, 6, 4, 8, 1, 15, 11, 0, 7, 10, 2))
SWAP_DATA = _bitswap((14, 3, 8, 12, 13, 7, 15, 4, 6, 2, 9, 5, 11, 0, 1, 10))
SWAP_OUT = _bitswap((15, 7, 6, 14, 13, 12, 5, 4, 3, 2, 11, 10, 9, 1, 0, 8))


def feistel(half, boxes, subkeys):
    """a round's function of the 8-bit halves: four s-boxes, each keyed by six bits of subkeys"""
    out = np.zeros_like(half)
    for table, inputs, outputs in boxes:
        aux = np.zeros_like(half)
        for k, b in enumerate(inputs):
            if b != -1:
                aux |= ((half >> b) & 1) << k
        v = table[(aux ^ subkeys) & 0x3F]
        out |= (v & 1) << outputs[0] | ((v >> 1) & 1) << outputs[1]
        subkeys = subkeys >> 6
    return out


def network(boxes, subkeys, x):
    """four rounds on the 16-bit x"""
    b, a = x >> 8, x & 0xFF
    a ^= feistel(b, boxes[0], subkeys[0])
    b ^= feistel(a, boxes[1], subkeys[1])
    a ^= feistel(b, boxes[2], subkeys[2])
    b ^= feistel(a, boxes[3], subkeys[3])
    return b << 8 | a


def schedule(subkeys, plan, value):
    """xor into the four rounds' 24-bit subkeys the bits of value that plan's (bit, position) name"""
    for bit, pos in plan:
        subkeys[pos // 24] = subkeys[pos // 24] ^ (((value >> bit) & 1) << (pos % 24))


def block_decrypt(sequence_key, counters, words):
    """the words read at the counters (word addresses), decrypted under the sub-key"""
    fn1, fn2 = [np.uint32(0)] * 4, [np.uint32(0)] * 4
    schedule(fn1, FN1_GAME_KEY, GAME_KEY)
    schedule(fn2, FN2_GAME_KEY, GAME_KEY)
    schedule(fn1, FN1_SEQUENCE_KEY, sequence_key)
    schedule(fn2, enumerate(FN2_SEQUENCE_KEY), sequence_key)
    middle = network(FN1, fn1, SWAP_COUNTER[counters & 0xFFFF])
    fn2 = [np.full(len(words), k, np.uint32) for k in fn2]
    schedule(fn2, enumerate(FN2_MIDDLE_RESULT), middle)
    return SWAP_OUT[network(FN2, fn2, SWAP_DATA[words])]


class Stream:
    """A read through the 315-5881 from IC22's byte offset `at` with a sub-key, as MAME's device
    gives it: substreams, each with an 18-bit head (compressed?, line length, line count), plain or
    compressed line by line. `words` bounds what is read of IC22."""

    def __init__(self, rom, at, sequence_key, words):
        words = min(words, (len(rom) - at) // 2)
        enc = np.frombuffer(rom, ">u2", words, at).astype(np.uint32)
        self.dec = block_decrypt(sequence_key, (at >> 1) + np.arange(words, dtype=np.uint32), enc).tolist()
        self.pos = self.hist = 0
        self.ready = False
        self.bit, self.bit2, self.bitpos, self.word = 7, 15, 0, 0
        self.line, self.prev = bytearray(512), bytearray(512)

    def decrypted16(self):
        """the next word: the cipher's output runs two bits ahead of the plain text's words"""
        dec = self.dec[self.pos]
        self.pos += 1
        res = (dec & 3) | (self.hist & 0xFFFC)
        self.hist = dec
        return res

    def start(self):
        """a substream's head"""
        self.block_pos = 0
        self.done = False
        if self.bit2 < 14:
            head = (self.word & 3) << 16
        else:
            self.hist = 0
            head = self.decrypted16() << 16
        head |= self.decrypted16()
        self.compressed = bool(head & 0x20000)
        self.lines = (head & 0xFF) + 1
        width = ((head >> 8) & 0x1FF) + 1
        self.size = self.lines * width
        if self.compressed:
            self.width = self.line_pos = width
            self.bit, self.bit2 = 7, 15
        self.ready = True

    def next_bit(self):
        if self.bit2 == 15:
            self.bit2 = 0
            self.word = self.decrypted16()
            self.bitpos = 0
        else:
            self.bit2 += 1
        res = (self.word >> (self.bit + (0 if self.bitpos & 1 else 8))) & 1
        self.bit -= 1
        if self.bit < 0:
            self.bit = 7
            self.bitpos += 1
        return res

    def line_fill(self):
        """decompress a line: runs of a literal byte, or copies of the line before, shifted by -1,
        0 or 1, coded by the trees (by the place in the line: its start, its body, its last 7)"""
        prev, cur = self.line, self.prev
        self.line, self.prev = cur, prev
        self.line_pos = 0
        n, i, bit = self.width, 0, self.next_bit
        while i != n:
            trees = TREES[0 if not i else 1 if i < n - 7 else (i & 7) + 1]
            node = 0
            while not node & 0x80:
                node = trees[bit()][node]
            if node == 0xFF:
                continue
            count = (node & 7) + 1
            if node & 0x40:
                offset = (0, 1, 0, -1)[(node >> 3) & 3]
                for _ in range(count):
                    cur[i ^ 1] = prev[((i + offset) % n) ^ 1]
                    i += 1
            else:
                byte = 0
                for _ in range(8):
                    byte = byte << 1 | bit()
                for _ in range(count):
                    cur[i ^ 1] = byte
                    i += 1
        self.block_pos += 1
        if self.block_pos == self.lines:
            self.done = True

    def read(self, length):
        """length bytes of plain text, each word high byte first as the loader reads the port"""
        out = bytearray()
        while len(out) < length:
            if not self.ready:
                self.start()
            if self.compressed:
                if self.line_pos == self.width:
                    if self.done:
                        self.start()
                    self.line_fill()
                out += bytes((self.line[self.line_pos + 1], self.line[self.line_pos]))
                self.line_pos += 2
            else:
                val = self.decrypted16()
                out += struct.pack(">H", val)
                self.block_pos += 2
                if self.block_pos == self.size:
                    self.start()
        return bytes(out[:length])


def read_ic22s(archive):
    """{set: IC22} from the 7z, each found by its SHA-1"""
    names = [SETS[s][0] for s in SETS]
    try:
        data = subprocess.run(["7z", "e", "-so", str(archive), *names], capture_output=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError) as e:
        sys.exit(f"7-Zip could not read {archive}: {e}")
    by_sha = {hashlib.sha1(data[i:i + 0x400000]).hexdigest(): data[i:i + 0x400000]
              for i in range(0, len(data), 0x400000)}
    out = {s: by_sha[v[1]] for s, v in SETS.items() if v[1] in by_sha}
    if "m" not in out:
        sys.exit(f"{archive} has no {SETS['m'][0]} with SHA-1 {SETS['m'][1]}")
    return out


def loader(rom):
    """the loader, as the header's first load entry (main boot) gives it"""
    at, dest, size = struct.unpack_from("<3I", rom, 0x360)
    assert dest == 0x0DE00000, hex(dest)
    return rom[at:at + size]


def program(rom, boot):
    """the program: the loader's 16 blocks read through the 315-5881"""
    out = b""
    for i in range(16):
        enc, at, size, subkey = struct.unpack_from("<4I", boot, LOADER_TABLE + 16 * i)
        out += Stream(rom, at, subkey & 0xFFFF, enc // 2 + 2).read(size)
    return out


def c_bytes(data):
    """the bytes as a C array's elements, 16 to a line"""
    return "".join(", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + ",\n" for i in range(0, len(data), 16))


def main():
    args = sys.argv[1:]
    if len(args) > 2 or args[:1] in (["-h"], ["--help"]):
        sys.exit(__doc__)
    archive = Path(args[0]) if args else ROOT / "roms" / "doa2m.7z"
    out = Path(args[1]) if len(args) > 1 else ROOT / "build" / "orig"
    ok = True
    files = {}
    for s, rom in read_ic22s(archive).items():
        boot = loader(rom)
        for name, data, sha in ((f"loader_{s}.bin", boot, SETS[s][3]), (f"main_{s}.bin", program(rom, boot), SETS[s][2])):
            got = hashlib.sha1(data).hexdigest()
            print(f"{name:14} {len(data):9,} bytes  SHA-1 {got}  {'ok' if got == sha else 'WRONG, should be ' + sha}")
            ok &= got == sha
            files[name] = data
    if not ok:
        sys.exit("nothing written")
    out.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        (out / name).write_bytes(data)
    for name, (at, size) in CUTS.items():
        (out / name).write_text(c_bytes(files["main_m.bin"][at - PROGRAM:at - PROGRAM + size]), newline="\n")


if __name__ == "__main__":
    main()
