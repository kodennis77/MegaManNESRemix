# Mega Man 7 stages: what is known, and the plan

Source: the player's own Mega Man 7 (SNES, USA), 2,097,152 bytes, CRC32 `2d947536`; a 512-byte copier header is ignored.
**State: only the reader exists. Nothing of Mega Man 7 is in the game yet**, and the reader has been tested on a made-up ROM only
(`test_mm7.py`), not on the real one.

```
python3 -I tools/crossover/mm7/render.py "Mega Man 7 (USA).sfc" OUT_DIR [STAGE ...]     (needs numpy and Pillow)
python3 -I tools/crossover/mm7/test_mm7.py
```

`render.py` draws each stage's two layers, its collision attributes and a version within the NES's colour limits. Never commit the pictures.

## Format

Little-endian. HiROM, so file offset = address & $3FFFFF. Stage number s = 0-13 (`$0B73`); 4 is Turbo Man, the others are not named yet.

| Table | Entry | |
|---|---|---|
| $C0:914F | 3 bytes | rooms: 8 x 8 u16 each, a byte offset into the structures |
| $C0:9179 | u16 | size of the rooms in words (64 a room) |
| $CA:5600 | 3 bytes | structures, relative to $CA:5600: 2 x 2 u16 block numbers (32 x 32 pixels) |
| $C0:91CD | 3 bytes | blocks: 2 x 2 tilemap words (16 x 16 pixels): tile 0-9, palette 10-12, priority 13, flip x 14, y 15 |
| $C0:91F7 | 3 bytes | one collision attribute (u8) per block |
| $C0:9195, 91B1 | u16, bank $C1 | front and back map: u8 width, u8 height, then room numbers. The game copies it into a 32 x 32 grid |
| $C0:ED2B | u16, bank $C0 | tile sets, stage s = entry $10 + s: u8 packed block, then (u16 bytes, u16 VRAM word) until a byte with bit 0 set. BG tile 0 is at VRAM word $1000 |
| $C0:E993 | 5 bytes | packed blocks: u24 address, u16 unpacked size |
| $C0:FB04 | u16, relative to itself | sub-palettes: u8 colour set, u16 backdrop. A later one changes some colours of those before it |
| $C0:8456 | u16, bank $C0 | colour sets: (u8 count, u16 address in bank $C4, u8 first colour) until count 0 |
| $C1:D2F5 | u16, bank $C1 | objects: u8 kind, 2 bytes, u16 x, u16 y (stage pixels) until a kind with bit 7 |

Packed: a control byte, high bit first. 1: two bytes, 6 bits length and 10 bits distance back. 0: one byte as it is.

Collision: the lookup at $C1:070E turns attribute $3C into 0 in the lower half of the block, so it looks like a half-height one.
What the other values mean is not known yet. $C0:EF48 lists per stage and section what else is unpacked (sprites, it seems).

Found in: [Syndrome](https://github.com/parasyte/syndrome) (level editor), [Yoshifanatic1's disassembly](https://github.com/Yoshifanatic1/Mega-Man-7-Disassembly)
(the pointer tables above were compared with it), and [MM7Recomp](https://github.com/desmou/MM7Recomp) (the memory layout in play). No code of theirs is used here.

## What does not fit, and what to do about it

| Mega Man 7 | This engine | Plan |
|---|---|---|
| two background layers | one | the front layer; the back becomes the shared colour, or a few still details |
| 15 colours a tile, 8 palettes | 3 a cell and a shared one, 4 palettes | reduce per room (`nespal.py` is the first try), then by hand where it is not readable |
| up to 1024 BG tiles | 256 at a time | tiles per part of the route, as Mega Man 4's rooms change theirs |
| rooms 256 high, view 224 | pages 240 high | pages follow the camera's stops, as Mega Man 9's (14 rows and one repeated) |
| larger Mega Man and enemies | NES size | Mega Man as he is; jumps and gaps have to be checked in play |

## Steps

1. Run the reader on the real ROM, fix what is wrong, name the stages and the attributes.
2. Pick the first stage: the one that loses least in `-nes` pictures and needs fewest tiles and gimmicks.
3. `src/mm6_crossover7.c`, modelled on `mm6_crossover9.c`: the terrain of that stage, reached with a command-line option. Banks and stage numbers after
   Mega Man 10's, so that older saves keep theirs. The ROM is optional until a stage is finished.
4. Its enemies, boss and weapon, then music, then the page on the stage select.
