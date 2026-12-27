"""Reads Mega Man 7 (SNES, USA) stages from the player's own ROM. Offsets only; no game data is in this file.
The format is described in MM7_STAGES.md."""
import zlib
from pathlib import Path

ROM_SIZE, ROM_CRC32 = 0x200000, 0x2D947536
STAGES = 14
# file offsets (HiROM: $C0:0000 = 0)
PAL_SETS, ROOMS, ROOM_WORDS, FG_MAP, BG_MAP = 0x8456, 0x914F, 0x9179, 0x9195, 0x91B1
BLOCKS, ATTRS, PACKED, TILE_SETS, STAGE_PALS = 0x91CD, 0x91F7, 0xE993, 0xED2B, 0xFB04
OBJECTS, STRUCTS = 0x1D2F5, 0xA5600
PACKED_COUNT = 184
STAGE_TILE_SET = 0x10       # tile set of stage 0
BG_CHR_WORD = 0x1000        # VRAM word address of BG tile 0
VRAM_TILES = 0x400


class Mm7Error(Exception):
    pass


class Rom:
    def __init__(self, data, check=True):
        if len(data) % 0x8000 == 512:
            data = data[512:]   # copier header
        if check and (len(data) != ROM_SIZE or zlib.crc32(data) != ROM_CRC32):
            raise Mm7Error('this is not Mega Man 7 (USA): %d bytes, CRC32 %08x' % (len(data), zlib.crc32(data)))
        self.d = data

    def u8(self, a):
        return self.d[a]

    def u16(self, a):
        return self.d[a] | self.d[a + 1] << 8

    def ptr(self, a):
        """a 24-bit pointer, as a file offset"""
        return (self.d[a] | self.d[a + 1] << 8 | self.d[a + 2] << 16) & 0x3FFFFF

    def unpack(self, index):
        """LZ: a control byte, high bit first; 1 = a copy (6 bits length, 10 bits distance), 0 = a byte"""
        if not 0 <= index < PACKED_COUNT:
            raise Mm7Error('packed block %d does not exist' % index)
        src, size = self.ptr(PACKED + 5 * index), self.u16(PACKED + 5 * index + 3)
        out = bytearray()
        while len(out) < size:
            ctrl = self.d[src]
            src += 1
            for bit in range(7, -1, -1):
                if len(out) >= size:
                    break
                if ctrl >> bit & 1:
                    n, back = self.d[src] >> 2, (self.d[src] & 3) << 8 | self.d[src + 1]
                    src += 2
                    if not n or not 0 < back <= len(out):
                        raise Mm7Error('packed block %d: bad copy at %d' % (index, len(out)))
                    for _ in range(n):
                        out.append(out[-back])
                else:
                    out.append(self.d[src])
                    src += 1
        if len(out) != size:
            raise Mm7Error('packed block %d: %d bytes, not %d' % (index, len(out), size))
        return bytes(out)

    def tile_set(self, index):
        """(block, [(bytes, VRAM word)]): one packed block, sent to VRAM in pieces"""
        a = self.u16(TILE_SETS + 2 * index)
        block, a, parts = self.d[a], a + 1, []
        while not self.d[a] & 1:
            parts.append((self.u16(a), self.u16(a + 2)))
            a += 4
        return block, parts


def rgb(c):
    return tuple((c >> s & 31) * 255 // 31 for s in (0, 5, 10))


class Stage:
    def __init__(self, rom, s):
        if not 0 <= s < STAGES:
            raise Mm7Error('stage %d does not exist' % s)
        self.rom, self.s = rom, s
        self.rooms = rom.ptr(ROOMS + 3 * s)
        self.nrooms = rom.u16(ROOM_WORDS + 2 * s) // 64
        self.structs = STRUCTS + (rom.u16(STRUCTS + 3 * s) | rom.d[STRUCTS + 3 * s + 2] << 16)
        self.blocks, self.attrs = rom.ptr(BLOCKS + 3 * s), rom.ptr(ATTRS + 3 * s)
        self.fg, self.bg = self.grid(FG_MAP), self.grid(BG_MAP)

    def grid(self, table):
        """rows of room numbers"""
        a = 0x10000 | self.rom.u16(table + 2 * self.s)
        w, h = self.rom.d[a], self.rom.d[a + 1]
        if not (0 < w <= 32 and 0 < h <= 32):
            raise Mm7Error('stage %d: a map of %d x %d rooms' % (self.s, w, h))
        return [list(self.rom.d[a + 2 + w * y:a + 2 + w * (y + 1)]) for y in range(h)]

    def room(self, n):
        """16 x 16 block numbers"""
        if n >= self.nrooms:
            raise Mm7Error('stage %d: room %d of %d' % (self.s, n, self.nrooms))
        out = [[0] * 16 for _ in range(16)]
        for i in range(64):
            st = self.structs + self.rom.u16(self.rooms + 128 * n + 2 * i)
            for q in range(4):
                out[i // 8 * 2 + q // 2][i % 8 * 2 + q % 2] = self.rom.u16(st + 2 * q)
        return out

    def block(self, b):
        """tilemap words TL TR BL BR"""
        return [self.rom.u16(self.blocks + 8 * b + 2 * i) for i in range(4)]

    def attr(self, b):
        return self.rom.d[self.attrs + b]

    def tiles(self):
        """32 bytes (4bpp) for each BG tile number; the stage's first tile set only"""
        vram = bytearray(32 * VRAM_TILES)
        for c in range(1, 16):      # in no set: the game makes them itself, each all of its colour
            vram[32 * c:32 * c + 32] = bytes((c >> (2 * (i >= 16) + (i & 1)) & 1) * 0xFF for i in range(32))
        index, parts = self.rom.tile_set(STAGE_TILE_SET + self.s)
        data, at = self.rom.unpack(index), 0
        for size, word in parts:
            to = 2 * (word - BG_CHR_WORD)
            if to < 0 or to + size > len(vram) or at + size > len(data):
                raise Mm7Error('stage %d: tiles for VRAM $%04X do not fit' % (self.s, word))
            vram[to:to + size] = data[at:at + size]
            at += size
        return bytes(vram)

    def palette(self, sub=0):
        """128 colours (15-bit). A later sub-palette changes only some colours, so all before it are applied first"""
        r, pal = self.rom, [0] * 256
        a = STAGE_PALS + r.u16(STAGE_PALS + 2 * self.s)
        for i in range(sub + 1):
            p = r.u16(PAL_SETS + 2 * r.d[a + 3 * i])
            while r.d[p]:
                n, src, to = r.d[p], 0x40000 | r.u16(p + 1), r.d[p + 3]
                for k in range(n):
                    if to + k < 256:
                        pal[to + k] = r.u16(src + 2 * k)
                p += 4
            pal[0] = r.u16(a + 3 * i + 1)
        return pal[:128]

    def objects(self):
        """(kind, b1, b2, x, y): x, y in stage pixels"""
        r, out = self.rom, []
        a = 0x10000 | r.u16(OBJECTS + 2 * self.s)
        while not r.d[a] & 0x80:
            out.append((r.d[a], r.d[a + 1], r.d[a + 2], r.u16(a + 3), r.u16(a + 5)))
            a += 7
        return out


def decode_tiles(raw):
    """SNES 4bpp -> numpy (n, 8, 8) of colour numbers"""
    import numpy as np
    t = np.frombuffer(raw, np.uint8).reshape(-1, 32)
    planes = np.stack([t[:, 0:16:2], t[:, 1:16:2], t[:, 16::2], t[:, 17::2]], 1)
    bits = np.unpackbits(planes[..., None], axis=3)
    return (bits * np.array([1, 2, 4, 8], np.uint8)[None, :, None, None]).sum(1).astype(np.uint8)


def draw_room(stage, n, px):
    """a room as 256 x 256 palette numbers (0-127); 0 = transparent"""
    import numpy as np
    img = np.zeros((256, 256), np.uint8)
    for y, row in enumerate(stage.room(n)):
        for x, b in enumerate(row):
            for q, w in enumerate(stage.block(b)):
                t = px[w & 0x3FF]
                if w & 0x4000:
                    t = t[:, ::-1]
                if w & 0x8000:
                    t = t[::-1]
                ty, tx = 16 * y + 8 * (q >> 1), 16 * x + 8 * (q & 1)
                img[ty:ty + 8, tx:tx + 8] = np.where(t, t + 16 * (w >> 10 & 7), 0)
    return img
