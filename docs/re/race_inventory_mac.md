# Every offline competition, and how it runs in the port (`race_inventory_mac`)

Tags as in `CLAUDE.md`: `[DATA]` the game's files, `[INF]` inferred, `[CODE]` readable exe, `[MEAS]` measured in a run.
The tables of section 5 are made by `tools/race_inventory.py` from the game's files and the logs of the test runs.

## 1. What there is [DATA]

`DBLicense` (34 rows: licences, championships, cups) and `DBEvent` type 11 (duels) name every race; each has its own
`Euro/Bnk/ig2/<race>.ig2`. The mode is the file's `gmth` (0 time attack, 1 speedtrap, 3 race, 10 speed), which is also the
last letter of a championship race's name (T, A, R, S). A race (`gmth` 3) with `lcpi` 0 and `nblp` 0 is an
**eliminator**: 17 files, 16 of them titled "Eliminator: ..."; the 17th is CHB3A04R "Race: Kawailoa forest", which has
the same fields and is run the same way [INF].

232 runs of a race in all: 78 on Ibiza, 154 on Hawaii (without the instant challenges on the road).

| | licence Ibiza | championship Ibiza | cup Ibiza | duel Ibiza | licence Hawaii | championship Hawaii | cup Hawaii | duel Hawaii |
|---|---|---|---|---|---|---|---|---|
| time attack | 19 | 16 | 3 |  | 39 | 21 | 6 |  |
| race |  | 22 | 2 | 2 |  | 42 | 5 | 3 |
| eliminator |  | 3 | 1 |  |  | 12 | 1 |  |
| speedtrap |  | 4 | 1 |  |  | 12 | 2 |  |
| speed |  | 4 | 1 |  |  | 9 | 2 |  |

## 2. What the runs showed [MEAS]

All 232 were run twice on 2026-12-28, once to win and once to lose, and every run came to its end.

| Island | Races | win run ended | loss run ended | neither |
|---|---|---|---|---|
| Ibiza | 78 | 78 | 78 | 0 |
| Hawaii | 154 | 154 | 154 | 0 |

- These are *warped* runs: the car is put before and behind each gate. They show that a race starts, counts its gates and gives
  its result, not that its road can be driven. In a loss run the clock starts at 1000 s and the opponents win at once.
- Every race starts. The first round was cut off where a bump into traffic near a police car opened the "Help: Chase Mode" pages in
  the middle of the race; that is changed, and those races were run again.
- `ended, log line broken`: another thread wrote into the line; the next race of the tour started, so this one ended.
- CI1N8A6T and CH2N8A1T have targets of 3279 s and 3472 s, so the loss run's 1000 s was still a win.
- The runs are from several builds, the last ones from `8340eaa`. All are from before the dead ends and loops came into
  the road network (`da8b93c`, roads_spec.md), which moved the opponents' course in 8 races.

Driven by the car itself (`-autorace`, no traffic; `8340eaa`, the last three rows `da8b93c`):

| Race | Type | What happened |
|---|---|---|
| CHC4B01R | race | all 9 gates, over the line at 175.9 s; the opponents came in at 163.4 - 173.3 s; "Beaten 8th of 8" |
| CHA7A01T | time attack | all 10 gates, 173.9 s against a target of 148.1 s: "Too slow" |
| CHA7B05R | eliminator | lap 1: Stuart Wintory out; lap 2: the player out at 136.8 s, "Beaten 7th of 8" |
| CHC4B04A | speedtrap | 3 of 5 radars (119.6, 141.7, 27.3 km/h), then "Out of time" at 150 s; all seven opponents finished |
| CHA7A04A | speedtrap | 2 of 3 radars (103.6, 7.2 km/h), then stuck in the middle of the road: "Out of time" at 130 s. Before the dead ends came into the road network: into the harbour, no radar |
| CHC4A05S | speed | 476,579 of 1,075,185 points, stuck three times: "Not enough points" |
| CHC4B01R | race | **won** with `-opponentdifficulty 0`: 174.25 s, 1st of 8, $2500, Next |

At the real difficulty no race has been won by a driven car. Seen in earlier builds of the branch: a loss and Retry starts the same race again; Restart and Quit race in
the pause menu; the championship's screen -> race -> result pages -> Next -> its screen with 1/6; and a save with 'Championship: Sant Antoni'
done, loaded again by a new start of the game: `complete`, and 'Championship high: East Ibiza' `open`.

## 3. The rules

**A championship** [DATA: help text, loc 6890]: its races in any order; a finished one is locked until the whole
championship is over; every race pays its prize to the first three; the end pays the championship's prize to the podium.
**A cup** [DATA: 6891]: the races in the given order, and only first place opens the next. In the port:

- a race counts once the player finishes it, in any place; a time attack or a speed race has to reach its target [INF];
- the points are 10 8 6 4 3 2 1 0 by place [CODE-dev]; a race without opponents gives the player 10 [INF];
- after the last race the player's place in the points table decides: 1st to 3rd completes the championship; lower
  clears its results, and its races can be driven again [INF: the texts only say that the podium is paid];
- a complete championship's races can all be driven again; its points stand [INF].

**Speedtrap (`A`)** [DATA: 199, 2188, 2244, 2397]: the average speed over all the radars counts, highest wins; `CtDw` is
the time to pass them all, in the order the player likes. The seven opponents' radar speeds are made from the file's
`SP2R` (160-240 km/h; outside 90-290 km/h it is a placeholder and 0.75 x the car's top speed is used): x (0.65 + 0.45 x the
opponent's difficulty), 10 % up or down at each radar, at most 0.95 x the car's top speed [INF]. A place counts only when every radar was passed in time.

**Eliminator** [DATA: 2238, 6979 "The car in last position at the end of each lap will be eliminated"]: 7 laps for 8 cars
(`NbIA`), the last car over the line on each lap is out, the last one left wins [INF for the lap count]. An eliminated car
leaves the road after 6 s [INF].

The police do not start a chase during a competition [INF]: the pursuit and its help pages would end the run.

**Speed (`S`)** [DATA: 2190 "Reach the minimum speed to score points. Score the most points to win."]: `tras` is the minimum
speed (90-160 km/h), `SPPG` the points to reach, `CtDw` the time (60-100 s). Points per second = the speed in m/s x 1000
[INF]: the files' own numbers fit that scale (CI1N6A6S: 1,079,392 points at over 120 km/h in 80 s is 32 s at the minimum
speed). Free route; no opponents [INF: no field in the files, `NbIA` is its default 3].

## 4. After the race: RESULTS.vmf (`race_result_screen.*`) [DATA: the movie's scripts]

`results` -> `score` (place or medal, time / points / average, prize) -> `challenge_rank` (the race's table) ->
`contest_rank` (the championship's points; not for a cup) -> `champ_reward` when the championship is over -> `end_menu`
(Next, or Retry / Quit after a lost cup race). A target missed or time run out shows `failed`: OK retries, Back leaves.
Next opens the championship's own screen. The movie asks "are you sure" for Retry and Quit; the port has no dialog there
and takes it as yes [INF]. Opponents still on the road get the time their pace gives [INF].

In a race the pause menu shows the movie's own race list: Resume, Restart, Quit race (a licence test: Stop test).

## 5. Every race

### Ibiza

| Kind | Type | Races |
|---|---|---|
| championship | eliminator | 3 |
| championship | race | 22 |
| championship | speed | 4 |
| championship | speedtrap | 4 |
| championship | time attack | 16 |
| cup | eliminator | 1 |
| cup | race | 2 |
| cup | speed | 1 |
| cup | speedtrap | 1 |
| cup | time attack | 3 |
| duel | race | 2 |
| licence | time attack | 19 |

| Kind | Competition | Race | Type | Gates | Rule | Opponents | Run to win | Run to lose |
|---|---|---|---|---|---|---|---|---|
| licence | ? | RSC4T01 | time attack | 4 | target 23 s |  | Passed | Out of time |
| licence | ? | RSC4T02 | time attack | 9 | target 25 s |  | Passed | Out of time |
| licence | ? | RSC4T03 | time attack | 4 | target 55 s |  | Passed | Too slow |
| licence | ? | RSC4T04 | time attack | 3 | target 33 s |  | Passed | Out of time |
| licence | ? | RSC4T05 | time attack | 4 | target 37 s |  | Passed | Too slow |
| licence | ? | RSC4T06 | time attack | 5 | target 121 s |  | Passed | Too slow |
| championship | Championship: Ibiza city | CHA7A01T | time attack | 11 | target 148 s |  | Passed | Too slow |
| championship | Championship: Ibiza city | CHA7A02R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Ibiza city | CHA7A03R | race | 11 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Ibiza city | CHA7A04A | speedtrap | 4 | 130 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: Ibiza city | CHA7A05R | race | 8 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Ibiza city | CHA7A06S | speed | 1 | 1875207 points over 110 km/h in 100 s |  | Passed | Not enough points |
| championship | Championship high: West area | CHA7B01T | time attack | 15 | target 165 s |  | Passed | Too slow |
| championship | Championship high: West area | CHA7B02R | race | 14 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West area | CHA7B03A | speedtrap | 6 | 160 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: West area | CHA7B04R | race | 9 | 3 laps | 7 | ended, log line broken | Beaten 8th of 8 |
| championship | Championship high: West area | CHA7B05R | eliminator | 5 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West area | CHA7B06R | race | 10 | point to point | 7 | Passed 1st of 8 | ended, log line broken |
| championship | Championship high: West area | CHA7B07T | time attack | 10 | target 156 s |  | Passed | Too slow |
| championship | Championship: Sant Josep | CHB4A01R | race | 9 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Josep | CHB4A02R | eliminator | 8 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Josep | CHB4A03T | time attack | 13 | target 144 s |  | Passed | Too slow |
| championship | Championship: Sant Josep | CHB4A04T | time attack | 11 | target 151 s |  | Passed | Too slow |
| championship | Championship: Sant Josep | CHB4A05R | race | 13 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Josep | CHB4A06T | time attack | 18 | target 221 s |  | Passed | Too slow |
| championship | Championship high: East area | CHB4B01R | race | 7 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East area | CHB4B02T | time attack | 16 | target 192 s |  | Passed | Too slow |
| championship | Championship high: East area | CHB4B03T | time attack | 12 | target 165 s |  | Passed | Too slow |
| championship | Championship high: East area | CHB4B04T | time attack | 14 | target 193 s |  | Passed | Too slow |
| championship | Championship high: East area | CHB4B05T | time attack | 8 | target 100 s |  | Passed | Too slow |
| championship | Championship high: East area | CHB4B06R | race | 14 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Antoni | CHC4A01T | time attack | 5 | target 102 s |  | Passed | Too slow |
| championship | Championship: Sant Antoni | CHC4A02R | race | 9 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Antoni | CHC4A03R | race | 6 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Antoni | CHC4A04R | race | 6 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Sant Antoni | CHC4A05S | speed | 1 | 1075185 points over 90 km/h in 90 s |  | Passed | Not enough points |
| championship | Championship: Sant Antoni | CHC4A06T | time attack | 8 | target 102 s |  | Passed | Too slow |
| championship | Championship high: East Ibiza | CHC4B01R | race | 10 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Ibiza | CHC4B02T | time attack | 7 | target 149 s |  | Passed | Too slow |
| championship | Championship high: East Ibiza | CHC4B03R | race | 7 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Ibiza | CHC4B04A | speedtrap | 6 | 150 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: East Ibiza | CHC4B05R | race | 8 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Ibiza | CHC4B06R | race | 12 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North coast | CHA6A01T | time attack | 14 | target 195 s |  | Passed | Too slow |
| championship | Championship: North coast | CHA6A02R | race | 11 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North coast | CHA6A03S | speed | 1 | 660790 points over 120 km/h in 80 s |  | Passed | Not enough points |
| championship | Championship: North coast | CHA6A04R | race | 15 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North coast | CHA6A05R | race | 8 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North coast | CHA6A06T | time attack | 13 | target 203 s |  | Passed | Too slow |
| championship | Championship high: Santa Eulària | CHA6B01T | time attack | 13 | target 182 s |  | Passed | Too slow |
| championship | Championship high: Santa Eulària | CHA6B02R | race | 13 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Santa Eulària | CHA6B03R | eliminator | 11 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Santa Eulària | CHA6B04A | speedtrap | 6 | 105 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: Santa Eulària | CHA6B05S | speed | 1 | 1015119 points over 135 km/h in 70 s |  | Passed | Not enough points |
| championship | Championship high: Santa Eulària | CHA6B06R | race | 12 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| licence | ? | RSA7T01 | time attack | 5 | target 26 s |  | Passed | Out of time |
| licence | ? | RSA7T02 | time attack | 13 | target 43 s |  | Passed | Out of time |
| licence | ? | RSA7T03 | time attack | 16 | target 57 s |  | Passed | Too slow |
| licence | ? | RSA7T04 | time attack | 10 | target 95 s |  | Passed | Too slow |
| licence | ? | RSA7T05 | time attack | 3 | target 67 s |  | Passed | Out of time |
| licence | ? | RSA7T06 | time attack | 6 | target 67 s |  | Passed | Too slow |
| licence | ? | RSA7T07 | time attack | 13 | target 61 s |  | Passed | Too slow |
| licence | ? | RSB4T01 | time attack | 5 | target 25 s |  | Passed | Out of time |
| licence | ? | RSB4T02 | time attack | 6 | target 66 s |  | Passed | Out of time |
| licence | ? | RSB4T03 | time attack | 16 | target 79 s |  | Passed | Too slow |
| licence | ? | RSB4T04 | time attack | 10 | target 67 s |  | Passed | Too slow |
| licence | ? | RSB4T05 | time attack | 9 | target 81 s |  | Passed | Out of time |
| licence | ? | RSB4T06 | time attack | 8 | target 74 s |  | Passed | Too slow |
| cup | Cup : Ibiza area 1 | CI1N1B4R | race | 17 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Ibiza area 1 | CI1N2C4A | speedtrap | 6 | 160 s | 7 | Passed 1st of 8 | Out of time |
| cup | Cup : Ibiza area 1 | CI1N3A7R | eliminator | 6 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Ibiza area 1 | CI1N4B4T | time attack | 18 | target 188 s |  | Passed | Too slow |
| cup | Cup : Ibiza area 1 | CI1N5A7T | time attack | 14 | target 218 s |  | Passed | Too slow |
| cup | Cup : Ibiza area 1 | CI1N6A6S | speed | 1 | 1079392 points over 120 km/h in 80 s |  | Passed | Not enough points |
| cup | Cup : Ibiza area 1 | CI1N7C4R | race | 17 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Ibiza area 1 | CI1N8A6T | time attack | 50 | target 3279 s |  | Passed | Passed |
| duel | DUELC4A | DUELC4A | race | 7 | point to point | 1 | Passed 1st of 2 | Beaten 2nd of 2 |
| duel | DUELB4A | DUELB4A | race | 11 | point to point | 1 | Passed 1st of 2 | Beaten 2nd of 2 |

### Hawaii

| Kind | Type | Races |
|---|---|---|
| championship | eliminator | 12 |
| championship | race | 42 |
| championship | speed | 9 |
| championship | speedtrap | 12 |
| championship | time attack | 21 |
| cup | eliminator | 1 |
| cup | race | 5 |
| cup | speed | 2 |
| cup | speedtrap | 2 |
| cup | time attack | 6 |
| duel | race | 3 |
| licence | time attack | 39 |

| Kind | Competition | Race | Type | Gates | Rule | Opponents | Run to win | Run to lose |
|---|---|---|---|---|---|---|---|---|
| licence | ? | RSA5T01 | time attack | 12 | target 35 s |  | Passed | Out of time |
| licence | ? | RSA5T02 | time attack | 5 | target 35 s |  | Passed | Out of time |
| licence | ? | RSA5T03 | time attack | 5 | target 68 s |  | Passed | Out of time |
| licence | ? | RSA4T04 | time attack | 17 | target 42 s |  | Passed | Out of time |
| licence | ? | RSA4T05 | time attack | 7 | target 50 s |  | Passed | Too slow |
| licence | ? | RSA4T06 | time attack | 17 | target 76 s |  | Passed | Too slow |
| licence | ? | RSA4T07 | time attack | 5 | target 157 s |  | Passed | Too slow |
| licence | ? | RSA3T01 | time attack | 10 | target 23 s |  | Passed | Out of time |
| licence | ? | RSA3T02 | time attack | 14 | target 50 s |  | Passed | Out of time |
| licence | ? | RSA3T03 | time attack | 16 | target 88 s |  | Passed | Out of time |
| licence | ? | RSA3T04 | time attack | 13 | target 170 s |  | Passed | Too slow |
| licence | ? | RSA2T05 | time attack | 7 | target 50 s |  | Passed | Out of time |
| licence | ? | RSA2T06 | time attack | 7 | target 65 s |  | Passed | Too slow |
| licence | ? | RSA2T07 | time attack | 20 | target 67 s |  | Passed | Out of time |
| licence | ? | RSA2T08 | time attack | 7 | target 167 s |  | Passed | Too slow |
| licence | ? | RSA1T01 | time attack | 12 | target 50 s |  | Passed | Out of time |
| licence | ? | RSA1T02 | time attack | 23 | target 52 s |  | Passed | Out of time |
| licence | ? | RSA1T03 | time attack | 23 | target 85 s |  | Passed | Out of time |
| licence | ? | RSA1T04 | time attack | 6 | target 74 s |  | Passed | Too slow |
| licence | ? | RSA1T05 | time attack | 6 | target 40 s |  | Passed | Out of time |
| licence | ? | RSA1T06 | time attack | 6 | target 42 s |  | ended, log line broken | Too slow |
| licence | ? | RSA1T07 | time attack | 14 | target 80 s |  | Passed | Out of time |
| licence | ? | RSA1T08 | time attack | 5 | target 222 s |  | Passed | Too slow |
| licence | ? | RSC3T01 | time attack | 10 | target 30 s |  | Passed | Out of time |
| licence | ? | RSC3T02 | time attack | 6 | target 140 s |  | Passed | Too slow |
| licence | ? | RSC3T03 | time attack | 17 | target 66 s |  | Passed | Out of time |
| licence | ? | RSC3T04 | time attack | 9 | target 127 s |  | Passed | ended, log line broken |
| licence | ? | RSC3T05 | time attack | 7 | target 48 s |  | Passed | Too slow |
| licence | ? | RSC3T06 | time attack | 8 | target 148 s |  | Passed | Too slow |
| licence | ? | RSC3T07 | time attack | 20 | target 50 s |  | Passed | Out of time |
| licence | ? | RSC3T08 | time attack | 17 | target 171 s |  | Passed | Too slow |
| licence | ? | RSB3T01 | time attack | 15 | target 49 s |  | Passed | Out of time |
| licence | ? | RSB3T02 | time attack | 11 | target 116 s |  | Passed | Too slow |
| licence | ? | RSB3T03 | time attack | 12 | target 78 s |  | Passed | Too slow |
| licence | ? | RSB3T04 | time attack | 13 | target 46 s |  | Passed | Out of time |
| licence | ? | RSB3T05 | time attack | 16 | target 175 s |  | Passed | Too slow |
| licence | ? | RSB3T06 | time attack | 11 | target 110 s |  | Passed | Out of time |
| licence | ? | RSB3T07 | time attack | 8 | target 56 s |  | Passed | Too slow |
| licence | ? | RSB3T08 | time attack | 25 | target 258 s |  | Passed | Too slow |
| championship | Championship: West Honolulu | CHC3A01R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: West Honolulu | CHC3A02R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: West Honolulu | CHC3A03R | eliminator | 5 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: West Honolulu | CHC3A04T | time attack | 7 | target 115 s |  | Passed | Too slow |
| championship | Championship: West Honolulu | CHC3A05A | speedtrap | 6 | 130 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: West Honolulu | CHC3A06R | race | 8 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Kaneohe bay | CHC3B01R | race | 7 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Kaneohe bay | CHC3B02T | time attack | 7 | target 166 s |  | Passed | Too slow |
| championship | Championship high: Kaneohe bay | CHC3B03R | eliminator | 8 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Kaneohe bay | CHC3B04T | time attack | 9 | target 146 s |  | Passed | Too slow |
| championship | Championship high: Kaneohe bay | CHC3B05R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Kaneohe bay | CHC3B06S | speed | 1 | 1013075 points over 130 km/h in 80 s |  | Passed | Not enough points |
| championship | Championship high: Kaneohe bay | CHC3B07A | speedtrap | 6 | 130 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: North shore | CHA5A01R | race | 10 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North shore | CHA5A02S | speed | 1 | 710251 points over 120 km/h in 60 s |  | Passed | Not enough points |
| championship | Championship: North shore | CHA5A03A | speedtrap | 6 | 170 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: North shore | CHA5A04R | race | 6 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North shore | CHA5A05R | race | 7 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North shore | CHA5A07T | time attack | 8 | target 135 s |  | Passed | Too slow |
| championship | Championship high: West shore | CHA5B01R | race | 9 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West shore | CHA5B02T | time attack | 15 | target 170 s |  | Passed | Too slow |
| championship | Championship high: West shore | CHA5B03R | race | 11 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West shore | CHA5B04A | speedtrap | 7 | 190 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: West shore | CHA5B05R | race | 8 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West shore | CHA5B06R | eliminator | 5 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: West shore | CHA5B07R | race | 8 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Wild lands | CHB3A01R | race | 10 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Wild lands | CHB3A02T | time attack | 14 | target 106 s |  | Passed | Too slow |
| championship | Championship: Wild lands | CHB3A03R | race | 16 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Wild lands | CHB3A04R | eliminator | 11 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Wild lands | CHB3A05T | time attack | 14 | target 143 s |  | Passed | Too slow |
| championship | Championship: Wild lands | CHB3A06R | eliminator | 8 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Central Oahu | CHB3B01R | race | 12 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Central Oahu | CHB3B02T | time attack | 18 | target 195 s |  | Passed | Too slow |
| championship | Championship high: Central Oahu | CHB3B03R | eliminator | 9 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Central Oahu | CHB3B04R | race | 15 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Central Oahu | CHB3B05T | time attack | 22 | target 200 s |  | Passed | Too slow |
| championship | Championship: Kahuku | CHA4A01T | time attack | 8 | target 155 s |  | Passed | Too slow |
| championship | Championship: Kahuku | CHA4A02R | race | 6 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kahuku | CHA4A05R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kahuku | CHA4A06A | speedtrap | 6 | 150 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: Kahuku | CHA4A07R | race | 7 | 4 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kahuku | CHA4A03R | eliminator | 4 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kahuku | CHA4A08S | speed | 1 | 2190517 points over 120 km/h in 90 s |  | Passed | Not enough points |
| championship | Championship high: Pearl Harbor | CHA4B01R | race | 10 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Pearl Harbor | CHA4B02T | time attack | 8 | target 135 s |  | Passed | Too slow |
| championship | Championship high: Pearl Harbor | CHA4B03S | speed | 1 | 1686929 points over 130 km/h in 100 s |  | Passed | Not enough points |
| championship | Championship high: Pearl Harbor | CHA4B04R | race | 7 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Pearl Harbor | CHA4B05T | time attack | 8 | target 100 s |  | Passed | Too slow |
| championship | Championship high: Pearl Harbor | CHA4B06R | race | 8 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Pearl Harbor | CHA4B07A | speedtrap | 5 | 95 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: Pearl Harbor | CHA4B08R | eliminator | 6 | 7 laps | 7 | ended, log line broken | Beaten 8th of 8 |
| championship | Championship: North Honolulu | CHA3A01R | race | 5 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North Honolulu | CHA3A02T | time attack | 14 | target 153 s |  | Passed | Too slow |
| championship | Championship: North Honolulu | CHA3A03T | time attack | 5 | target 115 s |  | Passed | Too slow |
| championship | Championship: North Honolulu | CHA3A04R | race | 15 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North Honolulu | CHA3A05R | eliminator | 6 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: North Honolulu | CHA3A06S | speed | 1 | 2350447 points over 140 km/h in 80 s |  | Passed | Not enough points |
| championship | Championship: North Honolulu | CHA3A07A | speedtrap | 7 | 90 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: North Oahu | CHA3B01R | race | 6 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: North Oahu | CHA3B02R | race | 6 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: North Oahu | CHA3B03R | race | 7 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: North Oahu | CHA3B06T | time attack | 10 | target 167 s |  | Passed | Too slow |
| championship | Championship high: North Oahu | CHA3B05R | race | 6 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: North Oahu | CHA3B04A | speedtrap | 7 | 175 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: North Oahu | CHA3B07S | speed | 1 | 1400284 points over 130 km/h in 70 s |  | Passed | Not enough points |
| championship | Championship: East shore | CHA2A01T | time attack | 9 | target 119 s |  | Passed | Too slow |
| championship | Championship: East shore | CHA2A02R | race | 9 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: East shore | CHA2A03R | eliminator | 5 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: East shore | CHA2A05R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: East shore | CHA2A06T | time attack | 6 | target 108 s |  | Passed | Too slow |
| championship | Championship: East shore | CHA2A04A | speedtrap | 7 | 170 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: East shore | CHA2A07S | speed | 1 | 1250998 points over 140 km/h in 60 s |  | Passed | Not enough points |
| championship | Championship high: Honolulu center | CHA2B01A | speedtrap | 6 | 140 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship high: Honolulu center | CHA2B02R | race | 8 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Honolulu center | CHA2B03R | eliminator | 6 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Honolulu center | CHA2B04T | time attack | 12 | target 167 s |  | Passed | Too slow |
| championship | Championship high: Honolulu center | CHA2B05R | race | 6 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Honolulu center | CHA2B06R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: Honolulu center | CHA2B07R | race | 8 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kawaihoa point | CHA1A01T | time attack | 8 | target 98 s |  | Passed | Too slow |
| championship | Championship: Kawaihoa point | CHA1A02R | race | 6 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kawaihoa point | CHA1A03R | race | 10 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kawaihoa point | CHA1A04R | race | 9 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kawaihoa point | CHA1A05T | time attack | 7 | target 114 s |  | Passed | Too slow |
| championship | Championship: Kawaihoa point | CHA1A06A | speedtrap | 7 | 150 s | 7 | Passed 1st of 8 | Out of time |
| championship | Championship: Kawaihoa point | CHA1A08R | race | 9 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship: Kawaihoa point | CHA1A07S | speed | 1 | 1315799 points over 150 km/h in 80 s |  | Passed | Not enough points |
| championship | Championship high: East Oahu | CHA1B01R | eliminator | 5 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Oahu | CHA1B03R | race | 13 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Oahu | CHA1B04R | race | 10 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Oahu | CHA1B07R | race | 11 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Oahu | CHA1B08T | time attack | 8 | target 210 s |  | Passed | Too slow |
| championship | Championship high: East Oahu | CHA1B09R | race | 14 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| championship | Championship high: East Oahu | CHA1B05A | speedtrap | 6 | 140 s | 7 | Passed [WARN] havok_collision.cpp:531: Havok: packfile magic not found | Out of time |
| championship | Championship high: East Oahu | CHA1B06S | speed | 1 | 1400911 points over 140 km/h in 70 s |  | Passed | Not enough points |
| cup | Cup : Hawaii area 1 | CH1N1A5T | time attack | 9 | target 139 s |  | Passed | Too slow |
| cup | Cup : Hawaii area 1 | CH1N2B3R | race | 15 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 1 | CH1N3A5A | speedtrap | 6 | 160 s | 7 | Passed 1st of 8 | Out of time |
| cup | Cup : Hawaii area 1 | CH1N4B3T | time attack | 14 | target 157 s |  | Passed | Too slow |
| cup | Cup : Hawaii area 1 | CH1N5A5S | speed | 1 | 1138277 points over 130 km/h in 90 s |  | Passed | Not enough points |
| cup | Cup : Hawaii area 1 | CH1N6A4R | race | 14 | point to point | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 1 | CH1N7A4R | race | 8 | 3 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 1 | CH1N8A4T | time attack | 10 | target 154 s |  | Passed | Too slow |
| cup | Cup : Hawaii area 2 | CH2N1C3R | race | 7 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 2 | CH2N2A3R | eliminator | 6 | 7 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 2 | CH2N3A3A | speedtrap | 7 | 160 s | 7 | Passed 1st of 8 | Out of time |
| cup | Cup : Hawaii area 2 | CH2N4C3T | time attack | 12 | target 287 s |  | Passed | Too slow |
| cup | Cup : Hawaii area 2 | CH2N5A2R | race | 8 | 2 laps | 7 | Passed 1st of 8 | Beaten 8th of 8 |
| cup | Cup : Hawaii area 2 | CH2N6A2S | speed | 1 | 1710013 points over 160 km/h in 80 s |  | Passed | Not enough points |
| cup | Cup : Hawaii area 2 | CH2N7A1T | time attack | 7 | target 143 s |  | Passed | Too slow |
| cup | Cup : Hawaii area 2 | CH2N8A1T | time attack | 50 | target 3472 s |  | Passed | Passed |
| duel | DUELA5A | DUELA5A | race | 10 | 2 laps | 1 | Passed 1st of 2 | Beaten 2nd of 2 |
| duel | DUELA2A | DUELA2A | race | 6 | point to point | 1 | Passed 1st of 2 | Beaten 2nd of 2 |
| duel | DUELB3A | DUELB3A | race | 8 | 3 laps | 1 | Passed 1st of 2 | Beaten 2nd of 2 |

## 6. Test commands

- `-racetour [part of a name]`: every competition of the island one after the other, a log line for each. To win:
  `-licensewarp -licensewarpdelay 0.1 -licensespeed 500`; to lose: `-licensespeed 20 -licenseclock 1000 -opponentswin`.
- `-autorace [km/h]`: the car drives a started race along its gates by itself.
- `-autoresults [s]`: OK every few seconds on the result pages. `-championship "<name>"` opens a championship's screen.
