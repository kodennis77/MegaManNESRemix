# usage: python3 -I test_mm7.py -- checks the reader on a made-up ROM, so no game file is needed
import struct
import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import numpy as np
import mm7lib as m
import nespal
import render


def made_up_rom():
    d = bytearray(m.ROM_SIZE)
    def put(a, *v): d[a:a + len(v)] = bytes(v)
    def w16(a, *v): d[a:a + 2 * len(v)] = struct.pack('<%dH' % len(v), *v)
    def ptr(a, to): put(a, to & 255, to >> 8 & 255, 0xC0 | to >> 16)
    s = 2
    ptr(m.ROOMS + 3 * s, 0xD0000); w16(m.ROOM_WORDS + 2 * s, 2 * 64)
    w16(0xD0000, *[0] * 64); w16(0xD0080, *([8] + [0] * 63))        # room 1: structure at 8, top left
    w16(m.STRUCTS + 3 * s, 0x100)
    w16(m.STRUCTS + 0x100, 0, 0, 0, 0, 1, 0, 0, 2)
    ptr(m.BLOCKS + 3 * s, 0xB8000)
    w16(0xB8000, 0, 0, 0, 0, 0x10 | 1 << 10, 0x4010 | 1 << 10, 0x8010 | 1 << 10, 0x10, 0x100, 0, 0, 0)
    ptr(m.ATTRS + 3 * s, 0x4D000); put(0x4D000, 0, 1, 0x3C)
    w16(m.FG_MAP + 2 * s, 0xF000); put(0x1F000, 2, 1, 0, 1)
    w16(m.BG_MAP + 2 * s, 0xF010); put(0x1F010, 1, 1, 0)
    # a tile whose top left pixel is colour 9 (planes 0 and 3), then a tile of FF, packed together and sent in two pieces
    tile = bytearray(32); tile[0] = 0x80; tile[17] = 0x80
    w16(m.TILE_SETS + 2 * (m.STAGE_TILE_SET + s), 0xF800); put(0xF800, 5, 32, 0, 0x00, 0x11, 32, 0, 0x00, 0x20, 0xFF)
    ptr(m.PACKED + 25, 0xE0000); w16(m.PACKED + 28, 64)
    # 80 00, a run of 15, 80, one byte from 2 back, 00, a run of 12: the first tile; FF and a run of 31: the second
    put(0xE0000, 0b00101010, 0x80, 0x00, 15 << 2, 1, 0x80, 0x00 | 1 << 2, 2, 0x00, 12 << 2, 1, 0xFF,
        0b10000000, 31 << 2, 1)
    w16(m.STAGE_PALS + 2 * s, 0x40); put(m.STAGE_PALS + 0x40, 3, 0x1F, 0x00, 4, 0xE0, 0x03)
    w16(m.PAL_SETS + 6, 0xF900); put(0xF900, 1, 0x00, 0x90, 25, 0)
    w16(m.PAL_SETS + 8, 0xF910); put(0xF910, 1, 0x02, 0x90, 1, 0)
    w16(0x49000, 0x7C00, 0x7FFF)
    w16(m.OBJECTS + 2 * s, 0xE000); put(0x1E000, 3, 4, 5, 0x34, 0x12, 0x78, 0x00, 0xFF)
    return bytes(d), s, bytes(tile)


class Reader(unittest.TestCase):
    def setUp(self):
        self.data, self.s, self.tile = made_up_rom()
        self.rom = m.Rom(self.data, check=False)
        self.stage = m.Stage(self.rom, self.s)

    def test_refuses_other_roms(self):
        with self.assertRaises(m.Mm7Error):
            m.Rom(self.data)

    def test_copier_header(self):
        self.assertEqual(m.Rom(bytes(512) + self.data, check=False).d, self.data)

    def test_unpack(self):
        out = self.rom.unpack(5)
        self.assertEqual(len(out), 64)
        self.assertEqual(out[0], 0x80)
        self.assertEqual(out[1:17], bytes(16))
        self.assertEqual(out[17], 0x80)

    def test_unpack_refuses_a_copy_from_before_the_start(self):
        bad = bytearray(self.data); bad[0xE0000] = 0x80
        with self.assertRaises(m.Mm7Error):
            m.Rom(bytes(bad), check=False).unpack(5)

    def test_tile_places(self):
        t = self.stage.tiles()
        self.assertEqual(t[32 * 0x10:32 * 0x11], self.rom.unpack(5)[:32])
        self.assertEqual(t[32 * 0x100:32 * 0x101], self.rom.unpack(5)[32:])

    def test_maps_rooms_attributes(self):
        self.assertEqual((self.stage.fg, self.stage.bg), ([[0, 1]], [[0]]))
        room = self.stage.room(1)
        self.assertEqual([room[0][0], room[0][1], room[1][0], room[1][1], room[2][2]], [1, 0, 0, 2, 0])
        self.assertEqual(self.stage.attr(2), 0x3C)
        with self.assertRaises(m.Mm7Error):
            self.stage.room(2)

    def test_palettes_add_up(self):
        self.assertEqual((self.stage.palette()[0], self.stage.palette()[25]), (0x1F, 0x7C00))
        second = self.stage.palette(1)
        self.assertEqual((second[0], second[25], second[1]), (0x3E0, 0x7C00, 0x7FFF))
        self.assertEqual(m.rgb(0x7C00), (0, 0, 255))

    def test_objects(self):
        self.assertEqual(self.stage.objects(), [(3, 4, 5, 0x1234, 0x78)])

    def test_flips_and_palette_row(self):
        img = m.draw_room(self.stage, 1, m.decode_tiles(self.tile * m.VRAM_TILES))
        self.assertEqual([img[0, 0], img[0, 15], img[15, 0], img[8, 8]], [25, 25, 25, 9])
        self.assertEqual(img[1, 1], 0)

    def test_render_writes_every_picture(self):
        with tempfile.TemporaryDirectory() as t:
            render.render(self.rom, self.s, Path(t))
            self.assertEqual(len(list(Path(t).glob('*.png'))), 4)


class NesColours(unittest.TestCase):
    def test_limits(self):
        img = np.random.default_rng(1).integers(0, 256, (64, 64, 3), np.uint8)
        out, changed = nespal.reduce(img)
        cells = [set(map(tuple, out[y:y + 16, x:x + 16].reshape(-1, 3).tolist())) for y in range(0, 64, 16) for x in range(0, 64, 16)]
        self.assertTrue(all(len(c) <= 4 for c in cells))
        self.assertLessEqual(len(set().union(*cells)), 13)
        self.assertGreater(changed, 0)

    def test_simple_picture_is_kept(self):
        img = np.zeros((32, 32, 3), np.uint8); img[:16, :16] = nespal.NES[0x21]
        out, changed = nespal.reduce(img)
        self.assertEqual(changed, 0)
        self.assertTrue((out == img).all())


if __name__ == '__main__':
    unittest.main()
