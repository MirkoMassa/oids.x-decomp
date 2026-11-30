# OIDS.X 10.0.4 — reverse-engineering notes

Target: `OIDS.X.app/Contents/MacOS/OIDS.X`, thin Mach-O PPC, 411904 bytes,
Carbon + AGL/OpenGL + DrawSprocket + QuickTime + IOKit HID. Symbols stripped.

## Code protection (must decrypt before decompiling)

* 197 KB of `__text` (0x10be0–0x41dc0) is RC4-encrypted at rest.
  `FUN_000050f0` (startup) finds four `li r0,0x4696` markers m1..m4
  (0x3b28, 0x5028, 0x10bdc, 0x41dc0), key = MD5(bytes [m2, m3+4)),
  RC4-decrypts [m3+4, m4) in place, then `MPDataToCode`.
* `FUN_000038xx`/`FUN_00003b10` additionally MD5s [m1, m4) into a global
  (integrity value, used later as anti-tamper — not a decryption key).
* Small inline blocks decrypt on demand via `FUN_00010954(ID, ...)`:
  block ID is bracketed by two `li r0,ID` words; key = MD5 of the region
  bracketed by `li r0,ID-1`, **in its original (still encrypted) state**.
  IDs 0x1211–0x1215 (0x1210 is the plaintext seed region).
* None of the keys depend on registration data.
* `re/tools/decrypt.py` + `re/tools/decrypt2.py` reproduce this offline;
  `re/decomp/all.c` is the Ghidra 12.2 decompilation of the decrypted file
  (1417 functions, ~99 % of text). `re/tools/funcs.py all.c show|find|callers`.

## Files

| File | Format |
|---|---|
| `Resources/graphics`, `Resources/oidani` | LHA lvl-0 archive, all members `-lh0-` (stored). Member name `RGBA%04X`. Payload: `"RAW RGB "`, u16 w, u16 h, then w*h big-endian ARGB words. If no pixel has alpha, black = transparent. |
| `Resources/OIDS.dat` | same container, two 16-byte members `mskc0080/0081` (registration/crypto material — read by `FUN_000051c4`; not yet analysed). |
| `Resources/OIDS.X.rsrc` | flattened resource fork: PICT, DITL/DLOG/ALRT (dialogs), `snd ` 16200–16234 (sound i = 16200+i), KCHR, HEXA ("TERROID" = default planetoid?), DATA 129 (registration form text). |
| `MacOS/OIDS.LIB` | legacy 1990 4-bit art. u16 N, N×u16 sizes, items back-to-back. Item: u16 w, u16 h, RLE nibble stream (`FUN_0002ef3c`), pixel values XOR 0xF, row stride = (w+15)&~15. Item numbers == RGBA sprite ids. Used at runtime only for collision profiles/hotspots. |
| `Galaxies/*` | see `src/galaxy.h`. 0x15a header + N×0x694 planetoids + N×4 checksum (`FUN_00027ed4`; `authorized` = all match). |

## Rendering

* `FUN_00037c70` frame begin: `glOrtho(0,w,h,0,0,1)`, viewport = playfield.
* Sprite descriptor (0x34 bytes, `FUN_000381e0`): +0 float angle, +4 u16 RGBA,
  +0xc/+0xe hotspot, +0x10 texture count, +0x20 alpha-test, +0x21 blend,
  +0x24 image record (id at +0x26, w +0x28, h +0x2a).
* `FUN_0002bd84(desc, x, y)` draws at (2x, 2y): **logic is half-resolution**.
* Sprite groups (descriptor address → first id, count): see `src/sprites.c`.

## Timing

* Logic tick every `DAT_0005b3d4` = 83 ms (0x14 in tutorial), measured with
  `UpTime` in ms (`FUN_0002f5a0`). Rendering interpolates (`FUN_000308e0`,
  `FUN_000301bc`… with fraction = elapsed/83).
* Main per-frame: `FUN_000319b4`. Update block (when a tick is due):
  `2fe30` snapshot, `3e7d8` ship, `32864` mothership, `2c434` ?, `113b0`
  enemy/base AI (12 KB), `3f3a8`, `3f9e4`, `2e630`, `16028`, `2faa4`, `2e57c`.
  Draw block: `40c84` camera, `3ee38` ship/terrain collision, `1428c`,
  `2e790`, `3f55c`, `16fcc`, `15a78`, `167a8`, `1564c`, `411a0`,
  `41044` terrain, `2e838`, `3f66c`, `1d7f8`, `2db78` bases, `24518`×30
  (particles), `14524`, `40938` ship, `33934`, `3fd2c`, `40424`.
  Then `30b50` centre messages, `31198` HUD.
* 464 functions are reachable from `FUN_000319b4` (`re/game_funcs.txt`).

## World

* Width 0x800 (wraps), playfield height ≤ 400 (800 px). Positions are 24.8
  fixed point (`x<<8`).
* Terrain: 128 columns × 16. Three layers per column (tile `DAT_00060038/
  0005ff38/0005fe38`, y `DAT_0005fd38/0005fc38/0005fb38`); -999 = none.
  Tile heights `DAT_0005a788`; per-tile 16-sample surface profile
  `DAT_00060138` built from OIDS.LIB items 56–87 (first colour-14 row/2).
  Hit test `FUN_00041460`, surface distance `FUN_00040374`, ground snap
  `FUN_000402c0`. Landing pad tile = 0x0e.
* Bases: 64 slots, arrays listed in `src/bases.h`. Frame start per type
  `DAT_0005a548`; draw `FUN_0002db78`. Teleporters = types 19–22.

## Player ship (`FUN_0003e7d8`, `FUN_0003ee38`)

| Global | Meaning |
|---|---|
| `DAT_0005a23c/0005a240` | x, y (24.8) |
| `DAT_00062bae/62bac` | x, y (integer) |
| `DAT_00062bb4/62bb0` | vx, vy |
| `DAT_00062b9a` | direction 0..30 (even), 0 = up; sprite = dir>>1 |
| `DAT_0005a252` | fuel (max 0x3fff); thrust costs 8/tick |
| `DAT_0005a24c` | shield (max 0xff); shield on costs 1/tick |
| `DAT_0005a250` | reserve ships (start 3 unregistered) |
| `DAT_00062b92` thrusting, `62b90` shield on, `62b84` recharging, `62b8c` landed, `62b88` bounce timer, `62b98` dead, `62b96` death timer |

Gravity +3/tick; thrust += 2·(`DAT_0005a2d8`[dir], `DAT_0005a318`[dir]).
Collision probes per direction: byte tables 0x5a488…0x5a528 + (7,6).
Landing: tile 0x0e, dir ≤ 2 or ≥ 30, |vx| < 0x180, 0 < vy < 0x200 → land;
vy < 0x300 → bounce (sound 7); else crash (`FUN_00040810`).
Keys: `DAT_000688c0[keycode]` with bindings `DAT_00068818` shield,
`6881a` left, `6881c` right, `6881e` recharge, `68820` NovaBomb,
`68822` fire, `68824` thrust. `FUN_0000b52c(n)` = HID gamepad equivalent.

## Mothership (`FUN_00032864`)

State `DAT_00062b4a` (0 hover/seek, 1 leaving, 2 arriving, 4 unloading…),
position `DAT_00062b6c/62b68` (24.8), velocity `62b60/62b5c`, docking flag
`62b86`, OIDs carried `62b82`, rescued `62b80/62b7e`.

## Sound

`FUN_0003d4c4(idx, 0, 1)` play, `(idx,0,0)` stop. Per-sound
(priority, loop, max simultaneous) at 0x5a358. Indices in `src/sound.h`.

## Photons (ported, `src/weapons.c`)

10 slots: state `DAT_000619a4`, age `61998`, x/y `61a50/61a28`, v `61a00/619d8`.
Fire `FUN_0003f228` every tick while the key is held (costs 1 fuel), v =
ship v + 0x30·dir, life 30 ticks, last 3 fade via palette `0x5b678`.
Impact: state 2, age 0x1b, 4 frames of sprite group 0x71d00. Dots are
`GL_POINTS` with the 16-colour palette at 0x5a258 (`FUN_0002c0f8`).
Note: the original runs ship/photon terrain checks once per *render* frame
against interpolated positions (`FUN_000301bc` writes the live globals,
`FUN_0002fe30` restores them each tick). The port checks per tick.

## Objects, bases, collisions (ported, `src/objects.c`)

* 50 object slots (0–29 enemies/debris, 30–49 OIDs); field arrays in
  `src/objects.h`. Types: 0 missile, 1/2 hell jet & saucer, 3 guard,
  4 burst-orb, 5 sphere, 6 OID, 7 Biocrete mother ship, 9 inducer, 10 reaper.
* AI `FUN_000113b0`; move `FUN_000153ac` (gravity +3, clamp to
  `0x5a428[type]`); spawn `FUN_00014e48` (limit `0x5a440`, negative = may
  recycle a lower-priority (`0x5a458`) slot ≥0x12c00 away); OIDs
  `FUN_00015150` (max 20); burst `FUN_00014d3c`.
* Helpers: `FUN_0002b4e8` Chebyshev vector, `FUN_0002b6c8/2b5b8` atan via 8
  octant tables 0x5b1b8–0x5b298, `FUN_0002b3b8` intercept (stack arg speed
  is always 0x400), `FUN_0002b7f0` steer, `FUN_0004021c` terrain lookahead,
  `FUN_0002b910` rotate-toward.
* Aggression `DAT_0005a238` = planetoid word 0x10 << 8, +0x80 per tick;
  `rnd()>>8 < aggr` gates firing. Planetoid word 0x12: low 10 bits spawn
  rate (`5a226`), high 6 bits shield damage (`5a224`). Planetoid settings
  bytes = enable flags per object type (home base spawn table 0x5b388).
* RNG `DAT_0005a230 = x*0xBB40E62D + 11`.
* Base AI `FUN_0002c434`: 1/2/3/7 gun bases, 4 missile launcher, 8 fuel
  depot (hose refuel), 9 gravity, 0x11 repulser, 0xd home base, 0xf shield
  generator (protects the home base below it; visible only when hit),
  0x10 tower (rises when approached, bursts), 0x12 sphere launcher,
  0x17 mothership pad, 10/11 2-/3-OID jails, 19–22 teleporters
  (`FUN_000178fc`). Some logic lives in the base renderer `FUN_0002db78`.
* Masks: `FUN_0003b6d8` scans LIB art for colour 14 per row (2 rows per
  half-res row). Sources: ship dir d = item 1+3d, shield 49, photon/shot 182,
  bases 124+k (`0x62494/0x623b0`), objects 0x12a+k (`0x62060/0x61eb8`).
  Test `FUN_00017dd8`, coarse box: |dx| ≤ 64 and vertical overlap.
* Scores: 8 decimal digits, `FUN_0003d9e4(n, pos)`, pos 7 = ones. Object
  kill `0x5a464[type]` tens, base kill `0x5a620` hundreds + `0x5a638`
  thousands, OID boarded 500, tower `(height>>2)+1` thousands.

## Player mothership (ported, `src/mship.c`)

* State `DAT_00062b4a`: 2 arrive (descend at 0x200/tick from y=-20 to y=80,
  ship docked), 1 release (clamp -10→+5, then ship drops with mothership
  velocity + 0x100) or fly off, 0 pick-up (appears when `c12 == 9` and
  either 8 OIDs aboard or none left), 3/4 home-planetoid pad (registered
  ending, not ported).
* Docked ship position: mothership + (0x1900, 0x1100 + clamp·0x100).
  Docking: clamp > 0, ship not landed, dir 0/30/2 with the nose under
  x+0x1f..0x21 and y within clamp+0x13.
* Docked: +300 fuel, +0x14 shield, unload one OID every other tick (+500),
  NovaBombs back to 4. When nothing is left to rescue it climbs off the top
  → `DAT_0005a22c` planetoid complete → `FUN_0002324c`: +20,000, next
  planetoid; after the last one phase = 0x37 (home planetoid / ending).
* Bonus ship per 8 OIDs: every time when registered, once otherwise
  (`DAT_0006a4a4`).
* New life `FUN_00033e5c` after 50 ticks dead (`FUN_000408e0` spends a
  reserve ship): enemies/shots cleared, aggression −0x20000.
* Hull mask = LIB item 190, height 0x13; ship bumps off it, shots and
  enemies hitting it are destroyed (`FUN_00015a78`).

## Front end, HUD, NovaBomb, exhaust (ported)

* Status display `FUN_00040424` (`src/hud.c`): score at (0,0) in the font,
  fuel gauge 0x6df00[fuel>>10] at x=0x44, shield 0x6e240 at x=0x59 (+6 =
  flashing while recharging), ship icons from x=100, carried OIDs (waving when
  it is time to go home), NovaBomb icons.
* Font: RGBA 0x384, 112 glyphs of 32x16 px from char 0x10, 16 px advance,
  "`<hex>" = palette colour, specials mapped by 0x5b668 (`FUN_0003e240`).
* Stars `FUN_00041afc` (one per column, not inside terrain, sometimes a
  small nebula), large nebulae `FUN_000418e4`; drawn by `FUN_000411a0`.
  The original uses a Mersenne Twister (`FUN_000353b4`) only here.
* NovaBomb `FUN_0003f7cc/3f9e4/3f938/3fd2c/16028`: tap = contact bomb (65
  ticks max), hold ≥5 ticks and release = mid-air detonation; fireball
  20 frames with LIB masks 113–122, flight masks 193–196.
* Exhaust = C++ `cExhaust` (`FUN_00023e28/23ed4/24138`): 32 puffs per
  emitter, scale 1/16 +0.036, alpha 0.35 −0.06, velocity ×0.75, spin.
* Shield bounce `FUN_00040d70`: ring probes 0x5b718/0x5b728.
* Warp screen `FUN_0002324c`: cockpit frame `FUN_000239d4`, star streaks
  `FUN_00022fa8`, instruments 0x6e858/0x6e4b0, "GALAXY:"/"WARP TO:".
* `FUN_00031198` is a debug overlay (FPS, key states), not the HUD.

## Registration (not ported, by decision)

The About box (`FUN_000074a0`, decrypted block 0x1211) compares eight bytes
(`DAT_00069090…` vs `DAT_00069080…`) derived from the unlock code and a
registration code built from the Mac's Ethernet MAC address
(`FUN_00011100`). Unlock codes came from Xavagus' web page. The port keeps
the unregistered rules (one bonus ship, 3 ships, no high-score entry, no
ending) and does not implement or bypass the check.

## Not ported

Galaxy editor, QuickTime intro movie, registered-only ending (mothership
states 3/4, OIDROMIDA), score posting, debug "cheat words"
(`FUN_00006394`: key0/key1/msg0/msg1/fps0..2/ss0/ss1).
