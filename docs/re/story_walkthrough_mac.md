# Story walkthrough: from LOGIN to the finale (Mac, session `story`)

What a new player meets, step by step, and where the port stops. Tags: `[CODE]` readable code of the Steam
`TestDrive2.exe` (addresses are of that exe; they differ from the `FUN_...` names in the older specs),
`[DATA]` game files, `[MEAS]` a run of the port, `[INF]` inferred, `[ENC]` in the encrypted band (not read).

"Before" is the tree at 2e01007, "now" is this branch. Section 9 is the second round (finale, first flight, FROG).

## 1. The retail step machine [CODE]

One function (0xadd930, jump table 0xadf390) runs the story. Events: 0xc0c0 enter, 0xc0c1 tick, 0xc0c2 leave.
The step is a field of the profile (+0x4c). When the game starts, state -1 enters the saved step (0xadd959).

| step | name | ends when |
|---|---|---|
| 0 | Avatar choice / First WalkMode | the garage is chosen |
| 1 | First Garage | the car leaves the garage |
| 2 | First Freeride | 90 s |
| 3 | Meeting Tess | the scene ends (callback 0xadd080: 3 -> 4) |
| 4 | Driving Tess | the mission TESSEVEN is done |
| 5 / 6 | Solar Crown exterior / interior | the scenes end (5 -> 6, 6 -> 7) |
| 7 | Used Car Dealer | a car is bought and C_EXPLAIN_FROG ends |
| 8 | Tuto FROG | a F.R.I.M. bank, or the third time the gauge falls to 0, or 300 s (0xadd420) |
| 9 | Go Home | the player goes into the caravan (mode 9); this step is not written to the profile |
| 10 | Home sweet home : Caravan | back in the car (0xadec0a): goal 4036, GPS to the school `ERS_C` |
| 11 | Done | - (free game) |
| 12 | Hawai First Freeride | under 40 m from the house `EPH_L0A` (0xadf046); after 300 s it starts again |
| 13 | Igloo First Intro | the scene C_IGLOO ends (callback: 13 -> 11) |

Step 12 is entered by the first landing on Hawaii (0x987f70): C_FIRST_TAKE_OFF, the house `EPH_L0A` is given
and becomes the home, C_FIRST_LANDED (CINE kind 0x29), then 0x9880c0 -> step 12.

## 2. The path of a new player

"Before" and "now" are the port. Evidence is a headless run (`-no3d -fixedtimestep -noaudio`, scripted presses)
and its log line, `[MEAS]` unless it says otherwise. The old build was run for: new profile, garage, restart at step 5,
step 8, step 10, `-newgame` over a save, and a failing write. The other "before" cells are read from its code.

| step | before (2e01007) | now | evidence | verdict now |
|---|---|---|---|---|
| LOGIN, new profile | works | the same | `-newprofile -playername StoryA`: `LOGIN: profile named 'StoryA' (saved)` | works |
| 0 avatar choice | the choice works | the same | `-newprofile`: `AVATAR_CHOICE: avatar 1 validated (male, caucasian) -> AVT_Male_Intro`. The walk to Tess and to the garage door was not scripted, so this part was not run to its end | works up to the choice; the rest **not tested** here |
| 1 garage | works; the walk to the car was skipped here with `-fwmseated` | the same | `-storystep 1 -fwmseated -fwmoutro`: `FIRST_WM: end of the garage, story step 2` | works |
| 1 -> 2 start money | **never paid**: the garage wrote step 2 itself and FREERIDE only pays below 2 | $27,000 | before: `end of the garage, story step 2`, save `money = 0`; now `FREERIDE: story start money +$27000 (now $27000)` | works |
| 2 first drive | works (90 s, then the white flash and the dream) | the same | `-storytime 5`: `step 2` -> `CINVIEWER: playing 'C_MEETING_TESS'` | works partly: the knock and the wake-up scene are off by default (`-wakeup`) |
| 3 meeting Tess | C_MEETING_TESS plays as the dream | the same | `CINVIEWER: end of 'C_MEETING_TESS' after 66.7 s` | works |
| 4 driving Tess | works; at 0 the clock stops and the drive goes on `[INF]` | the same | started 500 m from the goal, driven with `-autodrive`: `story step 4 Driving Tess: finish gate (9957.2, 9.8, 14856.5) ... passenger Tess`, `Driving Tess done with 199.4 s left -> story step 5` | works |
| 5 / 6 Solar Crown | the scenes play, but **a restart at 5, 6 or 7 went to a plain drive and the story never went on** | the saved step is entered again | save at step 5: `LOGIN: progression found (... step 5) -> continue in mode 12`, then `C_SOLAR_CROWN_E -> step 6`, `C_SOLAR_CROWN_I -> step 7 (SHOP)`. Before: `-> continue`, then `FREERIDE: driving from (36008...)` | works |
| 7 used car dealer | **first hard stop**: $0, the cheapest car is $15,000 and the story's shop has no way out without a car | $27,000, the car is bought | `SHOP: eval Ford Mustang FastBack: 24500 <= money 27000`, `bought ... for 24500, money 2500`, `end of C_EXPLAIN_FROG -> FREERIDE, story step 8` | works |
| 7 -> 8 the bought car | only in `Garage`, which is not saved; the drive went on in the first car | in the save and driven | `FREERIDE: driving the profile's car 371 'Mustang_Fastback_68'`; the save has `cars_owned = 371`, also after a restart | works |
| 8 Tuto FROG | **never ended** | C_INSTALL_FROG, Todd beside the player with his lines; ends as in the exe: bank / third lost chain / 300 s, when his last line is over | section 9.4 | works |
| 9 go home | the drive to the caravan existed, but 8 never led to it | reached from 8 | `step 9 'Go Home': GPS to the caravan (10514, 15743), route 260 m` | works |
| 10 caravan | **stayed at 10** | -> 11 when the player is back in the car, GPS to the school | walked out of the door: `left EPH_L0C_1254I`, `back in the car`, `step 10 -> 11`; after a restart: `step 10 -> 11 'Done': GPS to the Classic Racing School (11628, 15895)` | works |
| 11 free game | - | - | sections 4 and 5 | - |
| first flight to Hawaii | arrival at the airport, no house, no step 12 | C_FIRST_TAKE_OFF, C_FIRST_LANDED, then step 12 in Marco's car with him beside the player; the beach hut is given and is the home | section 9.3 | works |
| 12 -> 13 -> 11 | 13 was never left | under 40 m -> C_IGLOO -> 11 | `step 12 -> 13 'Igloo First Intro' (13 m from the house)`, `CINE: kind 43, C_IGLOO`, `end of C_IGLOO`, `(story step 11)`; the save then has `story_step = 11` | works |
| finale | the last cup pays its money, no scene, no credits | C_WIN_GAME, the credits, back to the drive | section 9.1 | works |

The whole chain in one save, without `-storystep`: LOGIN with a save at step 1 -> garage -> $27,000 -> C_MEETING_TESS -> Tess driven to the gate -> Solar Crown -> Mustang bought -> FROG -> 1.3 km driven to the caravan -> `step 9 -> 10`; a restart gave `step 10 -> 11`. Shortened by `-fwmseated -fwmoutro -storytime 5 -frogtime 5 -shopaim 0 -tp 10060,14960 -autodrive ...`. `[MEAS]`

## 3. The stops, in the order they hit a new player

**The first hard stop was step 7**, the used car dealer, for everybody who came through the garage.

1. No start money -> stuck at the dealer. Fixed. A save that is already past step 2 with too little money gets
   the same $27,000 at the dealer (save at step 7 with $0: `SHOP: no car within reach, story start money $27000`).
2. A restart at step 1, 5, 6 or 7 lost the story. Fixed (LOGIN enters the saved step, as 0xadd959).
3. The bought car was lost. Fixed.
4. Step 8 never ended, so no caravan and no phone calls (they need step 10). Fixed.
5. Step 10 never became 11 and nothing pointed to the school. Fixed.
6. Hawaii gave no house, and 13 stayed. Fixed.
7. The finale and the credits were not played. Fixed, section 9.1.

Not checked by a person at the wheel: the drives themselves (steps 2, 4, 9, every race). The headless runs jump to
the goal or use `-autodrive`, `-licensewarp` and `-licenseforce`.

## 4. After step 11: licences, championships, duels, cup

| part | original | port now | evidence | verdict |
|---|---|---|---|---|
| Racing schools | 8 licences (Ibiza A7/A6, B4, C4; Hawaii A5/A4, A3/A2, A1, B3, C3), tests in order `[DATA]` | all tests can be started; best times saved; the desk in the school was not used here | save with RSC4T01..05 passed, `-licensetest RSC4T06 -licenseforce pass`: `licence C4 obtained`, result screen `licence C4 6/6` | works (the pass was forced; not driven) |
| School first intro | CINE kinds 5 / 6 / 7 `[CODE]` | C_FIRST_INTRO at the first visit to each Ibiza school `[INF: the moment]` | section 9.5 | works (classic school run) |
| Hawaii licences and championships | the same tables `[DATA]` | the same code as Ibiza | warped through the gates: the licences and the C3 championships ended with a win; B3 only in part, A5 - A1 not run (`race_inventory_mac.md` 2 and 5) | partly tested |
| Championship opens with its licence | rule not readable `[ENC]` | needs the licence of its class `[INF]` | with C4: `'Championship: Sant Antoni' ... open`, the others `locked - You need the A7 licence` | works |
| "high" championship | - | needs the first one of its class `[INF]` | `locked - Complete Championship: Sant Antoni first` | works |
| A race | placing against opponents | `R` races: the place gives points, the podium gets the prize; `T` races: the time. Then the pages of RESULTS.vmf: result, table, points, menu | `race_inventory_mac.md` 2-4: one of each driven to the finish (8th of 8, too slow), wins only warped | works |
| `S` races (speed) | a speed score | points above the file's minimum speed, a goal inside the time | `race_inventory_mac.md` 2-3; wins only with `-licensespeed` | works; the points per second are `[INF]` |
| `A` races (speedtrap) | a score at the traps | the average over the radars against 7 opponents | `race_inventory_mac.md` 2-3; no whole race driven, wins only warped | works; the opponents' speeds are `[INF]` |
| Championship intro / podium | CINE kinds 8..0x17, 0x18..0x27 `[CODE]` | the 17 intros play before the first race of their championship, the end scenes after the last | sections 9.5 and 9.6 | works |
| Duel | after the championship of the class | the same; scene, race, reward car | `-duelnow C4 -licenseforce pass`: `C_DUEL_C4H_INTRO`, `race duelc4a result Passed  1st of 2`, `Duel won against Miami Harris`, `C_DUEL_C4H_WIN`, back in the drive | works |
| Ibiza cup | after every championship | opens when all are complete; its end plays C_WIN_CUP_1 | with every race passed: `'Cup : Ibiza area 1' ... open`; last race: `championship 'Cup : Ibiza area 1' complete (+$1000000)`, achievement 'King of Ibiza' | works |
| Hawaii cups | two cups, the second is the end of the game | the same rules, `[INF]`; each has its scene | section 9.1; the first cup's races ended with a win (warped), the second's races not run | partly tested |

`-duelnow` without `-licenseforce` plays the intro again and again: the flag fires in every new FREERIDE, it is not a
bug in the game.

## 5. Houses, Jane, casino, travel

| part | port now | evidence | verdict |
|---|---|---|---|
| Caravan | given at step 10 as the home; go in, go out | `-enterhouse EPH_L0C_1254I`: `house 'EPH_L0C_1254I' -> living room`, `left 'EPH_L0C_1254I'` | works |
| Home house | the caravan took the home back at every start, also from the Hawaii house. Fixed: it is given once | after the igloo run the save has `home_house = EPH_L0A_1276`; before the fix the next line was `House: 'EPH_L0C_1254I' is now the home house` | works |
| Buying a house | realtor | houses_spec | not tested in this session |
| Jane's mission | starts, the drive to the off-road school, the finish and the time limit | section 9.2 | works (run over the whole 5.3 km with a longer time limit; the 210 s are not proved) |
| Casino | the hall loads, 6 slot machines, roulette, poker, bar, cashier | `-gm CASINO`: `CasinoInterior: walking 'hall'` | the hall works; the games were not played in this session; the online modes are not there |
| Airport | open from the start | - | works, but the original opens it at global level 10 with the call HAWAI_CALL `[CODE]`; the port rings after 20 minutes `[INF]` |

## 6. Large pieces, not started: to agree on first

Estimates are for one agent session with testing; all of them need somebody to look at the result.

| piece | where in the port | data / code | estimate |
|---|---|---|---|
| Airport from level 10 | `phone_calls.cpp`, the airport spot | HAWAI_CALL rule | 1 - 2 hours, but it closes something that is open today: the owner decides |
| Online casino modes, clubs | - | casino_spec 8 | large, needs a server |

## 7. Saving

| check | before | now | evidence |
|---|---|---|---|
| A new profile is saved | yes | yes | `Profile: saved '...' (new profile)` |
| A restart goes on at the right step | only for steps 2-4 and 8+ | every step | save at 5, 7, 11; the chain save at step 10 came back with the bought car and went on to 11 |
| Two profiles do not mix | the save: yes. The licence photo was one file for all, and `-newgame` / `-newprofile` over a loaded game kept its money, cars and step | one photo per save folder; a new game starts empty and the old save is kept as `<save>.old` | `-newgame` over a save at step 11 with $99,999: before, the save still had step 11 and $99999 while the avatar was chosen; now `step 0, money 0`, and the `.old` file has the old values; about twenty runs with a `-savefile` each kept their own name, step and money. The photo path was not run, only read |
| A save that fails half way | **the old save was destroyed**: the short file was renamed over it and the log said `saved` | the old save is kept, a warning is logged | file size limit of 1024 bytes, as a full disk: before `save size 1024, last line cut`; now `writing '...profile.sav.tmp' failed, the old save is kept`, file unchanged |
| A half `.tmp` left by a crash | is overwritten, never read | the same | the same run, with a broken `.tmp` beside the save |

Not covered: a power cut right after the rename (the file is not `fsync`ed).

## 8. Test commands

`-newprofile -playername X -savefile <file>` (new game), `-savefile <file>` (continue), `-storystep N`, `-storytime s`,
`-frogtime s` (new), `-fwmseated -fwmoutro`, `-shopaim n`, `-riskdemo -riskevent`, `-travelto hawai`,
`-licensetest <race> -licenseforce pass | -licensewarp`, `-duelnow C4`, `-janequest finish`, `-enterhouse <spot>`,
`-gm CASINO`, `-loglicenses`.

## 9. Second round: finale, first flight, FROG lesson, schools

All runs are headless with a fixed time step unless "3D" is said; races were warped through their gates
(`-licensewarp`) or passed by force, never driven. `[MEAS]`

### 9.1 The finale

CINE kind 0x2d (0xd5f26f picks the cinematic, 0xd61131 the spot) `[CODE]`, bank `cups/cup_win.bnk`:

| cup | scene | spot | run |
|---|---|---|---|
| Ibiza | C_WIN_CUP_1 | ECD_FERR | last race -> save -> scene 14.8 s -> drive |
| Hawaii 1 | C_WIN_CUP_2 | EPH_L5Y | last race -> save -> scene 12.7 s -> drive |
| Hawaii 2 | C_WIN_GAME | ETUN_H | last race -> save -> scene 28.4 s -> drive -> credits (237 entries); 3D: podium car, cup, avatar |

- The profile is saved before the scene. The program was killed in the middle of C_WIN_GAME: the restart on that save
  stands at the finish line, the scene does not play again (nor do the credits).
- Back skips the scene and closes the credits. A missing bank (`-cinfail`) goes on to the drive and the credits.
- The credits: kind 4 is C_GENERIQUE, but `intro/generique.bnk` is not in the PC archives `[DATA]` and nothing that
  asks for it was found, so the map screen's credits roll starts after C_WIN_GAME `[INF]`.
- Found on the way: Hawaii's second cup is of the family `cup_h`, so its scene and its XP event RACING_CUP_HAWAI2 never came.

### 9.2 Hawaii and Jane

- Licence C3, last test by force: `licence C3 obtained`, C_WIN_LICENSE in ERS_C, the photo.
- `Championship: West Honolulu` opens with C3, the "high" one waits for it, the cups for all. Its last race against
  seven opponents: `CHC3A06R result Passed 1st of 8`, $164,000.
- Jane: time out gives C_LOOSE_E12_JAN and the drive. The finish gate stands on the road (1 m), but the nearest junction
  is 352 m away, and the GPS route ended at a junction: it said "arrived" there. The route now ends on the road beside
  a story target `[INF: the retail rule is in the encrypted band]`. Run with
  `-autodrive` over the whole 5.3 km and `-janetime 900`: `Jane event done with 622.7 s left, reward $3000`,
  C_WIN_E12_JAN, the drive. That is 277 s with four stops where the test driver got stuck; with the retail's 210 s and
  120 km/h it came 4 km and lost. The test driver steered to a point 120 m behind the gate: the GPS line closes 40 m
  before a target, and there it brakes. A player has to drive on through the gate.
- Her phone call (EVENT_JANE) rang during her own mission; calls now wait until it is over
  (built, not run).

### 9.3 First flight and step 12

- Ibiza -> Hawaii at step 11 without the beach hut: C_FIRST_TAKE_OFF (`eair_a.bnk`, 15.5 s), C_FIRST_LANDED
  (`isl_firstlanded.bnk` + `interior/iair_b.bnk`, 15.9 s), then the drive from the airport, 5.4 km to EPH_L0A. 3D looked at.
- Step 12 drives `Marco_Luzzini_Car` (DBEnvironnement: car 115, Zonda) with SPT_Marco_Luzzini as passenger; his line at
  100 s left; at 0 the GPS is set again. A car bought or taken meanwhile replaces his `[INF]`.
- A quit in the scenes: the save stands on Ibiza at step 11, the flight is taken again.
- Not stuck: step 12 -> flight to Ibiza = the player's own car and the free drive; back on Hawaii step 12 goes on.

### 9.4 FROG lesson

- The bought car leaves with C_INSTALL_FROG (`estol_b.bnk`, 19 s), after the save.
- Todd sits beside the player in steps 8 and 9. His lines are `pack_freeridefrog__<lang>.bnk`, by the tests of 0xadd420:
  01 start, 06 the level can be banked, 04 a crash with a running gauge, 03 the gauge up by more than 20 at once,
  05 standing still (once per stop), 07 the lesson lost, 08 on the way home `[CODE; INF: which file is which index]`.
- Run: 01, 05, 06, 07 and 08 were played (silent audio device); 03 and 04 did not come up in the runs.

### 9.5 Schools and championships

- First visit to a school: kinds 5 / 6 / 7 = `*_firstintro.bnk` with the school's room `interior/irs_<x>.bnk` (0xd605ba) `[CODE]`.
  Run in 3D at ERS_A, ERS_B and ERS_C. The player presses enter once more to go in.
- End of a championship, at the class's school (0xd5f0b0) `[CODE]`: 1st = C_A7_WIN_TESS, C_A3_WIN_STUART, C_B4_WIN_RYAN,
  C_C4_WIN_MIAMI, else a numbered win (C_ASPHALT_01..07, C_DIRT_01..03, C_CLASSIC_01..03); 2nd / 3rd = `_PODIUM_`, else `_LOOSE_`.
  Run: C_C4_WIN_MIAMI, C_ASPHALT_07, C_DIRT_02 (3D). The podium and lose scenes were not run.

New test flags: `-cinfail`, `-hawaitime s`, `-noflightcine`, `-noinstallfrog`, `-noschoolintro`.

### 9.6 Championship intros

`GMFreeRide::playChampionshipIntro`, table `kChampionshipIntros` in `gm_freeride.cpp`.

- CINE kinds 8..0xe = A1..A7, 0xf..0x13 = B1..B5, 0x14..0x17 = C1..C4, 0x2c = the cups. The bank and the spot of each come from
  0xd60460, the name from 0xd5f380: `C_<class>`, with `H` for the second championship of the class, `C_CUP_IBIZA1`,
  `C_CUP_HAWAI1` / `2` `[CODE]`. The A classes have no `H` scene `[DATA]`: those championships start without one.
- When: once per profile, before the first race that is started while no race of the championship is passed `[INF: the caller is
  not readable]`. The profile keeps `phone_state_ChampIntro<first race>`. The race starts after the scene, on its own grid.
- Cars: every `Entity__CinCar` of the bank (`CIN_CAR`, `CIN_CAR_001`..`008` in the first Hawaii cup, `CIN_CAR_MIAMI` beside the
  player's own `PLAYER_CAR` in C3H) `[DATA]`. A bank without one gets no car.
- A camera mounted in the car (C_B4 `B5_CAM_Plan_03`, C_A5 `CAM_Plan_06_TEST`): the Position track is parented and the first dword
  of the Heading track is 0xffffffff; then both tracks are points in the frame of `CIN_CAR`, where the camera is and what it looks
  at `[DATA]`, the car as the parent `[INF: the only one that fits]`.
- `avm<n>:<car>` messages: 3 and 4 = in the driver seat (Stuart in C_A1, Tess at the end of C_A5), 1 = on foot, 2 = on the actor's
  own tracks, which already place it in the car `[INF: from the scenes; the handler is ENC]`.
- `stb_b5_ryan_npc` and `stb_b5_chris_npc` are the only avatar clips of these banks with a track for the bone `ROOT` (kind 0x12,
  constant (-11.41, 0.16, 14.33)). Applied, the brothers stood 15 - 19 m away. The skeleton root now stays at the actor `[INF]`.
- Two cup scenes are authored below the ground of their spot: C_CUP_IBIZA1 by 3.9 - 4.2 m (in the sea), C_CUP_HAWAI2 by 1.6 - 2.2 m
  (under the asphalt between the tennis courts) `[DATA: measured against the collision]`. They are raised by 3.9 m and 1.78 m, and
  each character is then put on the ground `[INF: how the original does it is not known]`.

Run in 3D, 12 pictures of each scene looked at: all 17 play to their end and the first race starts after them. Through the menu
(C4, no 3D): the first start plays the scene, the second start on the same save does not, Back leaves it, `-cinfail` goes straight
to the race. Left: in C_B3 Chris swings the guitar through the picture of his face; the visibility keys of `CIN_CAR` (C_B4H,
C_CUP_IBIZA1) are not read; the time of day of the scenes was fixed by `-clock` in these runs.

Flags: `-champintro <A7 | B4H | CUP_IBIZA1 ...>` plays one, `-nochampintro` turns them off, `-logpnjat` prints where the
characters are and how far the ground is from their feet.
