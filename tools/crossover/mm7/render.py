# usage: python3 -I render.py "Mega Man 7 (USA).sfc" OUT_DIR [STAGE ...]
# For each stage: mm7-NN.png (front layer), mm7-NN-back.png (back layer), mm7-NN-nes.png (front layer in NES colours),
# mm7-NN-solid.png (collision attributes), and a line of facts that a port has to fit. Never commit the pictures.
import collections
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import numpy as np
from PIL import Image
import mm7lib
import nespal


def paste(grid, room):
    return np.concatenate([np.concatenate([room(n) for n in row], 1) for row in grid], 0)


def attr_picture(stage, n):
    out = np.zeros((256, 256, 3), np.uint8)
    for y, row in enumerate(stage.room(n)):
        for x, b in enumerate(row):
            a = stage.attr(b)
            if a:       # a colour for each value; what a value means is still to be found out
                out[16 * y:16 * y + 15, 16 * x:16 * x + 15] = (64 + a * 67 % 192, 64 + a * 131 % 192, 64 + a * 29 % 192)
    return out


def render(rom, s, out):
    stage = mm7lib.Stage(rom, s)
    px = mm7lib.decode_tiles(stage.tiles())
    pal = np.array([mm7lib.rgb(c) for c in stage.palette()], np.uint8)
    rooms = {n: mm7lib.draw_room(stage, n, px) for n in {n for g in (stage.fg, stage.bg) for row in g for n in row}}
    color = {n: pal[r] for n, r in rooms.items()}
    front = {n for row in stage.fg for n in row}
    nes = {n: nespal.reduce(color[n]) for n in front}
    attrs = {n: attr_picture(stage, n) for n in front}
    for name, grid, room in (('', stage.fg, color.get), ('-back', stage.bg, color.get), ('-nes', stage.fg, lambda n: nes[n][0]),
                             ('-solid', stage.fg, attrs.get)):
        Image.fromarray(paste(grid, room)).save(out / ('mm7-%02d%s.png' % (s, name)))
    blocks = {b for n in front for row in stage.room(n) for b in row}
    tiles = {w & 0x3FF for b in blocks for w in stage.block(b)}
    kinds = collections.Counter(stage.attr(b) for n in front for row in stage.room(n) for b in row)
    changed = sorted(((nes[n][1], n) for n in front), reverse=True)
    print('stage %2d: map %dx%d, rooms %d, blocks %d, tiles %d (the NES engine shows 256 at a time), objects %d' % (
        s, len(stage.fg[0]), len(stage.fg), len(front), len(blocks), len(tiles), len(stage.objects())))
    print('          attributes ' + ' '.join('%02X:%d' % (a, k) for a, k in sorted(kinds.items())))
    print('          pixels recoloured for the NES: %.0f%% on average, worst room %d: %.0f%%' % (
        100 * sum(c for c, _ in changed) / len(changed), changed[0][1], 100 * changed[0][0]))


def main():
    if len(sys.argv) < 3:
        raise SystemExit('usage: render.py ROM OUT_DIR [STAGE ...]')
    try:
        rom = mm7lib.Rom(Path(sys.argv[1]).read_bytes())
        out = Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        for s in [int(a) for a in sys.argv[3:]] or range(mm7lib.STAGES):
            render(rom, s, out)
    except mm7lib.Mm7Error as e:
        raise SystemExit(str(e))


if __name__ == '__main__':
    main()
