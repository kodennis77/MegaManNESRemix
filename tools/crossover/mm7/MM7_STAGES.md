# Mega Man 7 stages: what is known, and the plan

Source: the player's own Mega Man 7 (SNES, USA), 2,097,152 bytes, CRC32 `2d947536`; a 512-byte copier header is ignored.
**State: all eight Robot Masters' stages are in the game, chosen on Mega Man 7's page of the stage select: Cloud Man's, Freeze Man's, Slash Man's, Spring Man's, Junk Man's, Turbo Man's, Burst Man's and Shade Man's. Each has its intro, music, terrain, colours,
ladders, spikes, restart points, boss door, enemies, items, its Robot Master (he can be beaten) and his weapon (Thunder Bolt, Freeze Cracker, Slash Claw, Wild Coil, Junk Shield, Scorch Wheel, Danger Wrap, Noise Crush). Not done: a play of
any of them from start to end in one go; the music was never judged by ear.**
**The opening stage, the Robot Museum and Wily 1 to 4 are in the game too: the middle of that page opens a list of them (`mm6_select.c`, `mm6_wily7.c`). With that every stage of Mega Man 7 is in. Left out: the talks, the story scenes and the ending.**

```
MegaManNESRemix "Mega Man 6 (USA).nes" ... --mm7-rom "Mega Man 7 (USA).sfc" --mm2-stage cloud        (or freeze, slash, spring, junk, turbo)
```

```
python3 -I tools/crossover/mm7/render.py "Mega Man 7 (USA).sfc" OUT_DIR [STAGE ...]     (needs numpy and Pillow)
python3 -I tools/crossover/mm7/test_mm7.py
```

`render.py` draws each stage's two layers, its collision attributes and a version within the NES's colour limits. Never commit the pictures.

## Format

Little-endian. HiROM, so file offset = address & $3FFFFF. Stage number s = 0-13 (`$0B73`); 0 intro, 1 Freeze, 2 Cloud, 3 Junk, 4 Turbo, 5 Slash, 6 Shade, 7 Burst,
8 Spring, 9 Robot Museum, 10-13 Wily 1-4.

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
| larger Mega Man and enemies | NES size | Mega Man as he is; he jumps and walks as MM7's (`mm6_player7.c`) |

## In the game

- `src/mm6_crossover7.c`: reads the ROM (rooms, tiles, colours) and holds each stage's look. `mm6_crossover9.c`: the route
  (`[MM7]`) and the build. `src/mm6_enemies7x.c`: the objects; the clouds are its first kind.
- MM7's room is 256 x 256 and a page takes its rows 0-14 one to one, so object places are the same numbers. MM7's player stands 16 px above his feet, MM6's 12.
- **Mega Man has MM7's jump and walk in MM7's stages** (KODOS's decision, instead of changing the layout; `mm6_player7.c`): 67.9 px high, walk 1.80, fall 6.40 at
  most, measured. With MM6's jump (51 px, walk 1.4C) the 4-block gaps were passable to the pixel only and page 20 was a dead end. Nothing is added to the
  rooms and the clouds keep MM7's times. The slide is MM6's.
- Try every climb and gap from where the player really arrives, not from a restart point (page 20's puts him on the platform he could not reach), and from
  many take-off points, not one. Done on the main route: pages 1-4, 8-15, 19, 20, 24-28 (4-block gap: 16 frames to jump in).
- **Bit 13 of a block's words is "in front of the sprites"** (clouds at the start, windmills): `mm6x7_front`, the cell's M9_FRONT.
- **BG tiles 1-15 are in no tile set**: each is all of its colour (the insides of clouds and walls); `load_tiles` makes them.
- A ladder that leads up from the left half of a room needs a gate before its page (the route's last field), or the camera is not still and the room does not change.
- An attribute "solid upper half" under a wall is air here, or the passage below it is too low.
- Checked in pieces, from the restart points with energy held: the whole way from the start to the boss room (31 pages), and a restart after a fall on page 13.

Objects, measured in the running original: slots at $19C0, 64 bytes (type +10, subtype +11, x +5, y +8); player x $0C05, y $0C08. Enemy table at file
$9489 + 5 * type: block, sprite set, damage, one byte, energy. An object's class in the stage's list: 3 enemies and items, 2 controllers, 1 scenery. The clouds are type 18, moved by the stage's controllers (class 2).
The enemies' types, colours and behaviour are in `mm6_enemies7x.c`, each measured frame by frame. Simplified there: five chicks an egg, not eight; the
weather robot does not turn over (nor the weather); the red walker does not come apart; the fan's reach is a guess.

The opening stage (`mm6_open7.h`; slot 8, id 197, MM7 stage 0, 12 pages: rooms (7,2) to (18,2)). Stages without a Robot Master are slots 8 up (`mm6x_is_mm7x`): `mm6_wily7.c` has their flow (which are
cleared, save version 33 file byte 393, boss down, clear, back to the page; no intro screen: the hook at 3C:80C5 must also stand in `game.toml`), and as the bank aliases $B0-$BF hold eight stages, theirs are a set of
their own, `MM6X_SET_MM7X`. A stage that is not the first of its kind needs: `MM6X_MM7_STAGES`, a route, `k_look`, `k_colour`, names in `mm6_wily7.c`, `mm6_stats.c`, its song. QA: `MM6_WILY7_CLEAR=N` clears it after N frames.
A new zone of `k_look` in the middle of a street: the new page comes in with the old zone's colours (they change when the camera's page does), so the rows of both zones must be alike in the same order, or the page
must begin behind a gate. The street from page 3 to Bass has one set of rows for that reason (its own colours for the wrecks looked better standing still, and wrong for three seconds of walking). The pits' dark violet is nearest to a grey: `draw7` makes it $0C.
The Mad Grinder (page 8), measured: 32 energy, a shot takes 2, only the head can be hurt, the drum turns shots away. Rolls in 1 px a frame; rests about 127 frames; throws its mane (24 frames after the start, 149 in all: an
arc, over the floor faster and faster, back from the wall); rolls forward 120 px in 80 frames, throws again, rolls back, rests 63, leaps on its jets (17 to crouch, 20 up by 47 px, 9 there, 20 down, 48 rest). In MM7 it
has two screens, here one, so it goes 90 px. Its body is room 28 of the back map with colour sets 113 and 114, the rest sprite set $4E: nine twentieths of it are 45 sprites. Three Mets first, as in MM7.
Bass (page 11), measured: comes down as a beam, stands and fires every 30 to 88 frames (4 px a frame), jumps 17 frames after the player's shot (6 px a frame up, 72 px); after nine hits he stops, talks and goes. No words here.
Songs: 3 the stage, 22 Bass, 30 when he goes (seen in the sound memory of the running original). Left out: the talk, the truck he comes from, Auto's truck, the smoke.

The Robot Museum (`mm6_museum7.h`, MM7 stage 9): six rooms, no enemies, two doors (pages 3 and 4), the fight on page 5. Its shutters are MM6's boss doors, so `$0642` must be 0 when a stage begins, or a restart at page 3 shows a shut one
at its left edge. Set $62, colours 141 (three rows: the saucer, Wily, Guts Man): one picture of all three at a half and two thirds, 53 sprites. As a sprite cannot stand above the screen, its last frames are the same
picture 8, 16 .. px higher while its place stays at the top. The hole in the ceiling is put cell by cell, again and again (a menu draws the room anew).
Mash (type $4D, set $6D, block $6C, colours 160), measured: 28 energy, touch 6, only his head can be hurt. Rests 4 frames, winds up 23, jumps at the player (57 frames up to 97 px, the next 48 frames and 69 px, and so on),
lands 18, looks round 63. A hit sends the head flying for 239 frames; the body hops after him (47 frames, 1.5 px a frame) until it lies still, jumps to it (57), puts it on (18 + 77). 60 frames between two hits. A tile in his set's
own colours that no NES colour comes near can be led to one: `s_far[v][colour] = 0` after `mm6x7_far`. Songs: 13, 19. Left out: the talk with Wily.

Wily 1 (`mm6_wily71.h`, MM7 stage 10, id 199): 28 pages. Fourteen platforms on nine rails (`k_rail`, coordinates of the original's map; a platform turns over on the chain parts and cannot be stood on
there). All follow one clock in the stage RAM, so they need no slot while he is elsewhere; each is in the object list at both ends of its rail, and its height there says which platform it is.
Pages 19 and 20 are one shaft in the original; here they are two rooms, `on_up9` takes him up when he rises through the top, and falling takes him back. Attribute 0x32 is a ledge one can jump up
through: MM6 has no such tile, so three unseen platforms stand in front of its pictures (`k_ledge`). Page 22 is Bass between two shutters (the talk is left out), page 27 Guts Man rebuilt by Wily
(objects 78 and 82). His quakes lower the ceiling a row at a time, three at most, by writing the room's cells anew. Page 13's pillar is 80 pixels above the floor beside it and his jump is 68: it takes Rush Coil, in the original too.
Songs 15, 22 and 19. A way through the shaft for a test: from the page 18 ladder wait for
the platform at the bottom, jump over each chain, from the ledge take the platform that crosses the seam between the rooms.

Wily 2 (`mm6_wily72.h`, `mm6_turtle7.h`, MM7 stage 11, id 200): 24 pages, twelve parts (all MM6 allows: `MM6X_LAYOUT=1` prints how full they are; "conversion check 2" is a part with
too many 16x16 blocks, fewer colours of the wall make fewer). Belts ($36 right, $37 left, half a pixel a frame), springy side walls ($39). The tower (pages 15-17, 20): blocks that spit fire
(class 0, type 13) are drawn into the background as Turbo Man's vents; pages 15-17 are one shaft in MM7, here he jumps out of the picture from the block at its top (`mm6_en7x_tower_up`,
`on_up9`). MM7's rooms have 16 rows, the picture 15: a block on a room's edge has to move (page 15's first one). Moved or changed for his way up: page 15's first block (a row down), page 16's
lowest left one (a column left: while the picture climbs he rises 28 px without going sideways, so a block right above the way in stops him), page 17's ladder (three rows longer), and in the tower a jump
goes on above the picture (`tower_over`; MM6 holds him at its edge, which makes jumps between blocks at the top too short: look for that in every room with blocks near its top). **A room that is left upwards must be one of its own (`gates`) if he can
leave it left of the middle of its first page: the picture has to stand at the page's edge when it climbs, or the next room is drawn in the wrong place.** Page 10: Bass with Treble (type 78 sub 1, set $4A
frames 39-82, colours $73; the walls that keep him in are not to be seen). Page 23: the turtle machine (type 76, sets $79 and $7D, the latter raw, colours $A9; its shell is room 32 of the back map in palette 5),
background made anew every frame as the dinosaur, 107 tiles at most. The third restart is `.cp3` (`mm6_wily7.c`). Songs: 16, 22 (Bass), 19. A test player's copies (`dev-tools/mm7-bot`) must
be stopped after each run: a thousand of them fill the memory.

Wily 3 (`mm6_wily73.h`, `mm6_mask7.h`, MM7 stage 12, id 201): 36 pages, twelve parts. Two ways from page 16: right over 26 columns of spikes (17-20, Rush Jet), or the shaft down (23-27); they meet on page 33.
**Split parts only at a vertical change, a gate or a door: inside a row that scrolls sideways the camera sticks. A cell that changes takes a block number in every part, so let cells that change look the same.**
Longer ladders on pages 1 and 8 and a longer ledge on page 2: MM7 wants Rush Coil there. Liquids as Burst Man's (`mm6_liquid7.c`: orange 23-28, purple 28-31 once the crab machine of page 28 is beaten; it carries him up).
Rocket platforms (`ai_scoot`): count from 4 to 0, then burst. The guard, a flying mask (type 87, room 60 of the back map, set $7A, colours $AA), is background made anew every frame, about 97 tiles of 112. MM7's hall runs on
without an end; here the hall stands still and its floor is a belt to the left. Songs 17 and 19. **An object's timer is a byte: a round longer than 255 frames needs phases** (the crab machine never got to its flames).
Known and left: while the picture moves from page 3 to 4 the hall's brown lines are green for a second.

Wily 4 (`mm6_wily74.h`, `mm6_skull7.h`, `mm6_wily7.c`, MM7 stage 13, id 202): ten pages, six parts. 0-2 the shaft down with items and the teleporter, 8 the lift, 3-6 the shaft after the rematches, 7 the walking skull, 9 the capsule.
The lift (`hall_draw`) has four floors with two doors each. A door starts that Robot Master's own stage in his room (`mm6_wily7_refight`): a win gives no weapon and is no "beaten", a death or a win leads back to the lift, and after
the eighth he goes on to page 3. The save file keeps which are won (byte 394). MM7 fights them in one plain room of this stage. QA: `MM6_WILY7_WON=hex`, `MM6_WILY7_TRACE=1`. The skull (T_STRIDER, two thirds) and the capsule (T_WILYCAP,
three quarters) are background made anew every frame, 138 of 190 and 53 of 182 tiles; Wily's begging afterwards is left out. Songs 18, 19 and 20.
**Two ways between pages must not differ in both x and y (`way_from`). No background may be made while a room loads: guard with `!R(O_TYPE)`. Object class $90 kills at once, $D0 hurts. `s_last = 1` only for the last page. The stage RAM
has `EN_STAGE_RAM` bytes: three machines wrote past its end and savestates lost the rest; a new list of its bytes needs the `_Static_assert`.**
**Items (type 31): the sub-type's low four bits are the kind (0-9: small and large life, weapon energy and bolt, 1-UP, E-, W- and S-tank), the high ones its number. An item whose y is a floor's edge goes 8 px up, or MM6 hides it in the wall.
Tanks are kept once a game (`mm6_tanks.c`, keys $C000).**

## Steps

1. Done: the reader on the real ROM, the first stage's terrain, its moving clouds, enemies, items and boss.
2. Done: its weapon.
3. Done: the page on the stage select, his intro and the music.
4. Done: Freeze Man's stage, all of it (our stage 1).
5. Done: Slash Man's stage (our stage 2).
6. Done: Spring Man's stage (our stage 3).
7. Done: Junk Man's stage (our stage 4).
8. Done: Turbo Man's stage (our stage 5).
9. Done: Burst Man's stage (our stage 6).
10. The next stage. Besides the route, the look (`k_colour`, zones) and the objects, a stage needs a row in: `mm6_music7.h/.c` (k_song), `mm6_music.c` mm7_song_for, `mm6_select.c`
   k_mm7_cell, `mm6_weak.c` k_weak7, `mm6_enemies7x.c` (intro_at, k_master, k_pose, the name's frame), `mm6_intro7.c` k_name; and for the weapon in `gen_weapon_data.py`,
   `mm6_en7x_weapon_chr`, `mm6_wpn7.c`, `mm6_weapons.c/.h` (list, menu column, kind, savestate length), `mm6_wget.c`, `mm6_weak.c` pick_of.

Freeze Man's stage: what stands on ice slides (the floor kind 5 of MM6); ice that crumbles (T_BRIDGE) and the floor he freezes are switched cells (`mm6_crossover_switch`,
groups in `mm6_crossover7.h`), whose other picture is `s_alt`. The polar bear is drawn at three quarters: whole he is 71 sprites. Icicles that hang can be stood on; the
gap on page 9 needs one. Left out: the two rooms with the letter plate. A crawler that sits inside the rock in the original is left out too.

Freeze Man (type 43; ai_freeze), measured: he beckons until Mega Man shoots. Then again and again: he jumps up and throws an ice ball as he lands (it freezes Mega Man for about
90 frames), runs to the wall, jumps back and throws one at the floor, which freezes over from there; the next goes to the ceiling, and icicles fall from the middle
outwards, breaking the ice where they land. In MM7 Junk Shield does 4 to him and Scorch Wheel 3, everything else 1; here fire does 4. His intro is a block of ice that falls and breaks.
**His stage's weapon in $0B85 counts as "beaten": set it in the original and he is not there.**

Slash Man's stage. The two dinosaurs of the jungle (T_STEGO, T_RIDE) are put together from two or three frames of their set (k_stego, k_ride) and drawn at two thirds: whole
they are over 100 sprites. The big dinosaur (`mm6_rex7.h`, type 50) is drawn into the background: its body is a room of the back map, its head, arms and legs frames of its sets, put on one
canvas and cut into tiles each time it changes (`mm6x9_bt_*`, shared with Mega Man 9's elephant); page 20 has some 100 tiles free for it, and `mm6x7_page_tiles` restores the
page's own after it. Its room is still, so the route has a gate before it and after it. 28 hits on the head (MM7: about 32). `k_edit` takes single blocks out of a room (the clouds
behind it). The logs are a controller's in MM7 (k_log). An object below the screen is removed by MM6: what has to come back is hidden at its edge instead.

Slash Man (type 79; `mm6_slash7.h`), measured; his tiles: table $81:CD27, attacks set $61. Freeze Cracker does 6 to him in MM7, everything else 1; here Freeze Cracker 6 too, the other games' ice and water 4. Ours: his
wave of claws is there for 6 frames instead of 3 and smaller, for the 64 sprites; how soon he takes to the ceiling after hits is a fit to a few runs.

Spring Man's stage. Springs (floor, ceiling, wall) are floor kinds of the room's cells; what they do to him is in `mm6_player7.c`, measured. The big room (5 screens high in MM7) is
cut into single pages, one above the other; `on_up9` and a gate keep the changes still. Left out: the big room's upper left part and the letter plates. Up through it (tried jump by jump):
pads to page 21's ladder, to its top, drop left to the pad (22, 136, 224), pads (22, 56, 169) and (22, 40, 108), from there a low jump over the springs, their right end, page 23's ladder.
A ladder's end under a floor stops him, and a throw into the room above needs room there (`mm6_player7_room_above`), or he would be crushed.
Mega Man 9's shop opens with Start on the stage select: QA routes with `--mm9-dir` press A.

Spring Man (type 88; `mm6_spring7.h`), measured: he jumps at the wall or over him, punches from the air with a fist on a spring (type FIST), throws two coils that hop, and when touched
from the front he takes Mega Man, slams him into the ceiling (8 of 28) and throws him away. Slash Claw does 4 to him in MM7, Thunder Bolt and Wild Coil nothing (here 1), the rest 1. Left
out: what Thunder Bolt does to his looks. His red has yellow lights by eye.
Each Mega Man 7 stage has sprite banks of its own, two pairs (MM6X_MM7_ENEMIES in `mm6_enemies.c`). No room is left in the "keep" registry: new state goes into a struct that is kept already.

Junk Man's stage (`mm6_junk7.h`). The lift room (page 5) is shut until its Mets are done, 10 of them here, 696 frames in MM7: its shutters are switch cells (block 3, `M7_SW_IN`, `M7_SW_OUT`; groups 1 and 11 because only
those share an id between like cells, and the stage has 242 of 256). Barrels bear him and carry the crawlers. The cups rest 232 frames and fly 128, all at once, 720 frames a round. In the scrap he stands a row
deeper than its top ($3B bears, $0D above it does not). Left out: MM7's other way from x 8 to x 13 (Freeze Cracker on the molten metal), what Thunder Bolt does to the generator.

Junk Man (`mm6_junk7.h`), measured, 28 energy: calls boxes down, draws scrap to himself for 160 frames, throws the heap, leaps out of the scrap onto him, takes his shield, jumps, sends it off; twice, then two jumps and one with a box.
Thunder Bolt does 4 to him in MM7, Wild Coil 1; the others gave no reading. Drawn at three quarters, the heap at two thirds.
Junk Shield, weapon 73, MM7's weapon 3: three units of energy, three groups 120 degrees apart, 32 px out, 64 frames a round; a second press sends them off at 4 px a frame. Freeze Man is weak to it (4).
MM7's weapons have a sprite bank pair of their own, 638/639 (`WPN_KINDS7_FIRST`): the fourth was full at 257.

Turbo Man's stage (`mm6_turbo7.h`). The truck (T_TRUCK, three fifths of its size: 38-41 sprites) races along to page 3; the post there is switch cells (`M7_SW_OUT`) and opens when it is beaten, as the road train's cab does
(`M7_SW_IN`, page 27) when its eye is. The flames of the vents (pages 14-16) and of the shaft (18-21) are pictures put into the background each frame (`mm6x9_bt_*`); after pokes `page_chr7` no longer knows the page's tiles, so
`mm6x7_page_tiles` has to put them back, also on the way out of such pages. The shaft's clock starts anew in each room for who is late. The road train is the back layer (`mm6x7_behind`), its hills behind it.
Falling into a room below with the picture still scrolling: `mm6_en9x_pit_cam` holds him till the camera is there; MM6 alone takes him for fallen.

Turbo Man, measured, 28 energy: calls four flames, jumps, sends them (2, then 1 a hit; where they land they burn on), looks about, draws him in at 2.5 px a frame for 158 frames, folds into a car (4), races across and back. In MM7
Thunder Bolt and Scorch Wheel do nothing to him (here 1), the others 1; he is weak to Noise Crush. Here water, ice and magnets do 4 (ours).
Scorch Wheel, weapon 74, MM7's weapon 4, sprite set $3F (table $81:BFC9): two units of energy, four balls 16 px round him for 16 frames, then 4 px a frame along the floor; ends at the first thing it meets. Slash Man 4, Freeze Man 3.

Burst Man's stage (`mm6_burst7.h`, `mm6_liquid7.c`). The liquids: orange on pages 6-13, purple on 13 (once the crab machine is beaten; it rises), 14, and as a tide on 15-17 and 23-27. The original mixes their colour with
the picture; ours is the picture's own colours exchanged below the surface before the sprites are drawn (`mm6_view.c`, overlay 128), so `--screenshot` does not have it: use `--present-out`. It is not painted over menus, the
weapon screen or a black picture (`shown`). What bears Mega Man on the purple one is an unseen one-way platform under his feet (T_RAFT). The crab machine is not in the stage's list of objects; `burst_build` places it.
Left out: the letter plates and the two side rooms. The ladder of page 18 is only just in reach in the original too, from the very edge of the post; `mm6_player7.c` lets him catch a ladder's lower end 8 px earlier.

Burst Man, measured, 28 energy: three soap bubbles, four bubbles that rise under Mega Man and carry him to the spikes, a jump (27 px, 94 high), three mines that home in, close round him and lift him at 2 px a frame unless he
struggles (10 presses here). In MM7 Freeze Cracker and Scorch Wheel do 4, his own weapon nothing, the others 1.
Danger Wrap, weapon 75, MM7's weapon 7, sprite set $42 (table $81:C025): two units of energy, a bubble with a mine that drifts up, with Down a mine that goes off after 180 frames. Cloud Man's weakness (4 here, not measured).

Shade Man's stage (`mm6_shade7.h`). Two ways: the pumpkin (page 14) breaks the floor if it falls at the left (down to pages 26-36, the dark hall and the lift) or the right wall (up to pages 15-25, the roof); both meet at
page 37. In MM7 only fire lights the candles of the dark hall, here any shot does, for 600 frames; the stone ledges are hidden in the dark in the original too. The lift goes on only when its zombies are done. MM6 changes to a room above only from a
ladder, so where he jumped up out of the picture (page 8 to 9) the ladder runs on, and page 9's floor is level there: `k_put` in `mm6_crossover7.c` sets tile ids by row (rooms show rows 0-14, row 15 is out of sight).
The moon behind the roof is left out.

Shade Man, measured, 28 energy: rises, glides over to the other side, hangs, swoops down; whom he gets he lifts up and bites. After three swoops he comes down, his eyes send two rays that turn Mega Man to stone for
110 frames, then his Noise Crush from the ground and the air; when it comes back to him he fires one twice as big. Drawn at three quarters. Wild Coil does 3 to him here.
Noise Crush, weapon 76, MM7's weapon 6, sprite set $41: it comes back from a wall, and if Mega Man catches it his next shot is the big one, free and of twice the damage. Weak to it: Turbo Man (3), and the bosses weak
to MM2's Quick Boomerang. A sprite set whose tiles are raw must also be in `k_raw` (`mm6_enemies7x.c`), or it is not drawn; set $41's table has only 7 entries, so `raw_tiles` uses frame 0's. Next free weapon tile: 139.

**Play a new stage with the bot** before giving it out: it found that the lift room could not be left. It searches with forked copies of the running game (a patched `cyc_host.c`, not in the repository), some
50 tries a second, for a way through given places; the keys it finds are a normal `--input` route.

Wild Coil, weapon 72: sprite set $5D, its tiles raw (table $81:C114), MM7's weapon 8. Weak to it: the bosses weak to MM1's Super Arm.

Slash Claw, weapon 71: sprite set $64 (table $81:C132), MM7's weapon 5, at three quarters. Weak to it: the bosses weak to MM1's Rolling Cutter. MM7's other weapon numbers: 3 Junk Shield,
4 Scorch Wheel, 6 Noise Crush, 7 Danger Wrap, 8 Wild Coil. The save states and the shared energies have room for all eight already (69-76).

Cloud Man (type 61; `mm6_enemies7x.c` ai_cloud), from the running original, 28 energy: slot byte +3 is his step, +46 his energy; the bolts are type 67, the
balls on the floor are in another list of objects ($0EC0 up, type 12). A Robot Master's tiles are raw in the ROM and loaded for each frame (table of set $6E:
$81:CF9D). They would not fit beside the stage's 1266, so the last room has a second set of tiles (mm6_enemies7x.c s_chr[][1]).
Ours: 60 frames without harm after a hit, the balls' damage (2), the bolt's length, floor where MM7 has pits at the room's side, no rain or dark sky.
He is 47 sprites: with the energy bars and Mega Man more than the console's 64, so he flickers with NO FLICKER off. Pictures for QA: `--present-out FILE
--present-every N`; `--screenshot` shows only the console's 64.

Thunder Bolt, weapon 69 (`src/mm6_wpn7.c`, numbers there; tiles `mm6_en7x_weapon_chr`, the order in `tools/crossover/weapons/gen_weapon_data.py`): sprite set $5C, its
tiles raw for each frame as a Robot Master's (table $81:C09C). In MM7 the weapon in use is $0BC7 (2 Thunder Bolt), its energy $0B87. It is won with the
stage's bit in `mm6_weapons_mm7` (save version 32), and has the menu's column MM7. Weak to it: the bosses that are weak to MM1's Thunder Beam (`mm6_weak.c`).
Cloud Man's own weakness in MM7 is Danger Wrap; bombs, drills and fire from the other games do 4 to him too, our choice.
QA: `MM6_WPN_MM7=1 MM6_WPN_EQUIP=69`.

Freeze Cracker, weapon 70: sprite set $40, its tiles raw (table $81:BFEB), MM7's weapon 1, energy $0B85. Weak to it: the bosses weak to MM1's Ice Slasher. A sprite bank
pair holds 256 framesets and the fourth (MM1, 9, 10, 7) was full, so weapons from 50 up have no "all frames in a loop" set there; 13 are free now. The log's
`[weapons] too many frames` means that none of the crossover weapons work.

Stage select (`mm6_select.c` fit_mm7; page 14, as 7 was the rematch room's): the portraits are 48 x 48 px in packed block 26, 16 tiles a row, colour sets 4 and $20
(`mm6x7_portrait`). Cells: Spring, Freeze, Slash / Cloud, -, Junk / Turbo, Burst, Shade; MM7's stage numbers there 8 1 5 / 2 - 3 / 4 7 6. All eight are open. To open a new
one, put our stage number and its picture's colours in `k_mm7_cell`. QA: `MM6_SELECT_PAGE=14`.
To see the original's: in a stage, $0B79 = 0, $0B7A = 1, $DF = 4, $E0-$E2 = 0.

Intro (`mm6_intro7.c`, run by `mm6_intro9.c`): the times and speeds are measured. Its border is tiles 400-411 of the same block, the names are sprite set $7F
(block 132, frame 0 Cloud Man, 14 Freeze Man; each second frame is the stage's motto: Cloud, Junk, Shade, Slash, Burst, Turbo, Spring, Freeze). A new stage needs its name's frame and colours, and three frames of its boss (`mm6_en7x_intro`).

Music (`mm6_music7.c`; asked for in `mm6_music.c` `mm7_song_for`): the notes come from the ROM while they play, the NES sounds are ours. Song table at file $50033, 3 bytes each
from $50000: length, address in the sound chip's memory, then 8 track addresses (high byte first, like every address in a track). Songs: 4 select, 5 Freeze Man, 6 Cloud Man, 9 Slash Man, 10 Spring Man, 14 Robot
Master, 21 intro, 24 the lab, 26 weapon get, 28 stage clear; the game over's is not found (MM6's plays). A track's bytes:
- $20 up: a note, low 5 bits its key (0 a rest), high 3 its length, 192 >> (7 - n) ticks. MIDI's key = octave * 12 + key - 1 (+ 24 octave bit, + transposes).
- 00 triplet, 01 slur, 03 octave up: on / off; 02 the next note half longer; 04 sets the three (bits $20, $40, $08). 05 tempo (2 bytes): tempo / 256 ticks each 16 ms.
- 06 held part of a note / 256, 07 volume, 08 instrument, 09 octave, 0A transpose all, 0B transpose, 0C tuning, 0D slide, 18 pan, 19 main volume, 1A vibrato (2), 1B / 1C echo (2 / 1), 1D release.
- 0E-11 repeat (times, address), 12-15 leave it on its last time (bits as 04, address), 16 go to, 17 end.
Checked against a recording of the original: notes and tempo of song 6 fit over 37 s; song 5's lead and bass against the ROM's notes. Ours: which tracks the four channels play (`k_song`; a new stage's song needs a row), the
sounds (`k_tone`, `k_drum`), the bass an octave up; slides and echo are left out. QA: `MM6_MUSIC_DEBUG=1`, `--wav-out FILE`, `MM6_WGET_GAME=6` for the weapon get song (the other games' screens keep theirs).

Windows build from Linux: use llvm-mingw (clang), not GNU MinGW: its linker gives wrong addresses for this project's weak functions, and the game crashes at the start
(`en5x_*_kind`). `-DCMAKE_TOOLCHAIN_FILE=` one for `x86_64-w64-mingw32-clang`, `-DSDL2_DIR=` SDL2's mingw package, `-DNESRECOMP_DISK_RECOMPILER=` the `nesrecomp-host/NESRecomp` of a
Linux build, `-DNESRECOMP_BUILD_PROFILE=release`, `-DCMAKE_EXE_LINKER_FLAGS=-static`. Checked in Wine: 26 pictures and the sound the same as Linux's. The program holds code made from
the builder's own Mega Man 6: never share it.
