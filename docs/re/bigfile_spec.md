# Bigfiles (`.big` + `.map`): the retail archives

Reader: `source/filesystem/big_archive.{h,cpp}`. Tool: `otdu2_big_tool` (`tools/big_tool`).

Started from a public format description
(<https://github.com/rehan-remade/universal-modder/blob/main/knowledge/games/test-drive-unlimited-2/tdu2-archive-and-container-formats.md>),
then corrected against the five retail Steam archives (`bigfile_EU_1..5`, build 2847). No code was taken from any
other tool.

## `.map`

A regular XMB document (`docs/formats.md`), big endian, so its own type table describes it `[DATA]`:

    Directory { SINT32 Version; UINT64 Hashcodes[]; File Files[] }
    File      { SINT32 UncompressedSize; SINT32 CompressedSize; SINT32 BigfileOffset }

* Both arrays have one element per file; `Hashcodes[i]` belongs to `Files[i]`.
* `CompressedSize` is **0 for every PC entry**: the payload is stored as is and takes `UncompressedSize` bytes
  `[DATA]`. The description above calls the record `{ int32 size; int64 offset }`: the "high half" of that offset is
  the zero `CompressedSize`. It happens to read the same, but it is not the layout.
* `BigfileOffset` is typed SINT32 but must be read **unsigned**: four of the archives are larger than 2 GB
  `[DATA]`.
* The Xbox 360 `.map` files have the same schema with a non-zero `CompressedSize` `[DATA]`. The reader refuses
  compressed entries; that compression is not decoded.
* The reader looks the fields up by name and refuses any other layout. The type records come in a different order
  in each file, so do not hardcode the type indices.
* The names are not stored, only their hashes.

## Path hash

    v = 0xFAC432B10CD5E44A
    for each byte b:  v = ((v << 8) | b) ^ T[v >> 56]     (index taken before the shift)
    hash = v with its two 32-bit halves swapped

`T` is the usual MSB-first CRC table of the polynomial `0x0060034000F0D50B`. The path is lowercase with `/`,
relative to the game root. The constants are `[DOC]`; the way they combine was found by trying the variants
against the one published pair, `euro/bnk/avatar/avatar_face_fx.bnk` = `29EB451710E98BEA`, which is also an entry
of the 360 `bigfile0.map` `[DATA]`.

## `.big`

* No header; `BigfileOffset` counts from the start of the file. The entries tile the whole file: no gap, no
  overlap, and the last one ends at the end of the file, in all five archives `[DATA]`.
* Every payload byte is XORed with the repeating key `D7 A8 E2 D4` `[DATA]`.
* The key restarts at each entry `[DATA]`: 5,503 entries are not 4 byte aligned, and in `bigfile_EU_1` 3,621 banks
  are recognised that way against 987 with a key running from the start of the file.
* The PS3 archives use the same `.map` but their payloads are not masked `[DATA]` (`bigfile0.big`). Not supported;
  `verify` fails because it recognises no payload.

## Checking an archive

    otdu2_big_tool verify <bigfile_EU_1.big>

Every entry must lie inside the archive and not overlap another one, and each bank (`KNAB` at +8) must state the
entry's size in its header (+0x18). The count of recognised banks / XMB files shows whether the key is right.

| Archive | Files | Banks | Bytes not covered | Result |
|---|---|---|---|---|
| `bigfile_EU_1` | 5,268 | 3,621 | 0 | OK |
| `bigfile_EU_2` | 1,460 | 1,381 | 0 | OK |
| `bigfile_EU_3` | 1,462 | 1,462 | 0 | OK |
| `bigfile_EU_4` | 1,717 | 1,679 | 0 | OK |
| `bigfile_EU_5` | 752 | 752 | 0 | OK |

## In the game

`GSFile` (`source/filesystem/gs_file.*`) mounts every `.map` / `.big` pair of the game root at start. The order for a
path is: `<mods>`, the enabled mod packages, the loose game file, then the archives. The archives are only read.
Archive names are searched from the last to the first, so an update archive (`TDU2v*`) would win over `bigfile_*`
`[INF]`; the five Steam archives share no entry `[DATA]`. A damaged or unsupported archive is left out with a
warning. `-nobigfiles` ignores them all.

    otdu2_big_tool find <game folder> <game path> ... [-mods <folder>]

prints where the game reads a path from.

**Limit:** the archives hold hashes, not names, so `listFolder` and `resolvePath` only see loose files. Every caller
was checked (2026-12-28):

| Caller | With the archives |
|---|---|
| shaders, `EdenShaderSystem::initialize` | loose files in the Steam version: 113 libraries |
| radio songs, `RadioPlayer::load` | named by `sound/radio/setup.xmb`: 65 songs, the same three stations as with loose files |
| shop pictures, `MapScreen::loadRealtorPreviews` | named by the spot record, see below: Ibiza 47 banks |
| scenes of the scene editor, `ListSceneFiles` | the port's own files, never in an archive |
| `icons/fuel.png`, `props/*`, `ObjMesh`, `TunerParts` (`resolvePath`) | the port's own / mod images, never in an archive |
| interior list of the scene editor, asset viewer, UI viewer, `-dumpflashart all` | developer tools: the list only shows loose files; opening a bank by its path works. Unpack with `otdu2_big_tool extract` to browse |

**Spot names** `[DATA]`: a `spots.bin` record holds the first 8 characters of the building name (+8) and the
identifier of the whole name (+0). The identifier only adds the characters up in 8 slots, so taking the known ones out
leaves the rest: `ETUN_A` + id -> `ETUN_A_1275I` (`CompleteIdentifier`, `source/shared.h`). 115 of the 207 records of
the three islands name a bank in `frontend/allres/mapscreens/spots/`; the others are houses (their pictures are in
`realtorscr/`), `EDI_B` / `ENC` buildings, the hotel and the casino.
