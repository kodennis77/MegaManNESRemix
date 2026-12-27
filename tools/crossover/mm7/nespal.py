"""Redraws a picture with the NES's limits on background colours: one shared colour, and four sets of three more, one set
for each 16 x 16 cell."""
import numpy as np

# NES colours as RGB, a common approximation; $0D-$0F, $1D-$1F ... are left out (black is $0F)
NES = {}
for _row, _text in enumerate((
        '666666 002A88 1412A7 3B00A4 5C007E 6E0040 6C0600 561D00 333500 0B4800 005200 004F08 00404D',
        'ADADAD 155FD9 4240FF 7527FE A01ACC B71E7B B53120 994E00 6B6D00 388700 0C9300 008F32 007C8D',
        'FFFEFF 64B0FF 9290FF C676FF F36AFF FE6ECC FE8170 EA9E22 BCBE00 88D800 5CE430 45E082 48CDDE',
        'FFFEFF C0DFFF D3D2FF E8C8FF FBC2FF FEC4EA FECCC5 F7D8A5 E4E594 CFEF96 BDF4AB B3F3CC B5EBF2')):
    for _i, _c in enumerate(_text.split()):
        NES[_row << 4 | _i] = tuple(int(_c[k:k + 2], 16) for k in (0, 2, 4))
NES[0x0F] = (0, 0, 0)
NUM = sorted(NES)
RGB = np.array([NES[n] for n in NUM], np.int32)
_W = np.array([3, 6, 1], np.int32)      # the eye sees green best, blue least
DIST = (((RGB[:, None] - RGB[None]) ** 2) * _W).sum(2)


def nearest(img):
    """RGB picture -> index into NUM for each pixel"""
    flat = img.reshape(-1, 3)
    cols, inv = np.unique(flat, axis=0, return_inverse=True)
    near = (((cols[:, None].astype(np.int32) - RGB[None]) ** 2) * _W).sum(2).argmin(1)
    return near[inv.reshape(-1)].reshape(img.shape[:2])


def _best(hist, back):
    """the three colours that serve a histogram best beside the shared one"""
    chosen, err = [back], DIST[:, back]
    for _ in range(3):
        cost = (np.minimum(err[:, None], DIST) * hist[:, None]).sum(0)
        k = int(cost.argmin())
        chosen.append(k)
        err = np.minimum(err, DIST[:, k])
    return chosen


def reduce(img, rounds=12):
    """(RGB picture within the limits, share of pixels whose NES colour had to change); sides are multiples of 16"""
    idx = nearest(img)
    h, w = idx.shape
    cells = idx.reshape(h // 16, 16, w // 16, 16).swapaxes(1, 2).reshape(-1, 256)
    hist = np.stack([np.bincount(c, minlength=len(NUM)) for c in cells])
    back = int((hist > 0).sum(0).argmax())      # shared: the colour in the most cells
    sets = [_best(hist.sum(0), back)]
    cost = lambda s: hist @ DIST[:, s].min(1)
    while len(sets) < 4:                        # start the next set at the cell served worst
        worst = np.min([cost(s) for s in sets], 0).argmax()
        sets.append(_best(hist[worst], back))
    for _ in range(rounds):
        pick = np.argmin([cost(s) for s in sets], 0)
        new = [_best(hist[pick == i].sum(0), back) if (pick == i).any() else sets[i] for i in range(4)]
        if new == sets:
            break
        sets = new
    pick = np.argmin([cost(s) for s in sets], 0)
    remap = np.stack([np.array(s)[DIST[:, s].argmin(1)] for s in sets])
    out = np.stack([remap[p][c] for p, c in zip(pick, cells)])
    changed = float((out != cells).mean())
    out = out.reshape(h // 16, w // 16, 16, 16).swapaxes(1, 2).reshape(h, w)
    return RGB[out].astype(np.uint8), changed
