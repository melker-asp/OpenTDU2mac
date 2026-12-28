# Bigfiles (`.big` + `.map`): the retail archives

Reader: `source/filesystem/big_archive.{h,cpp}`. Tool: `otdu2_big_tool` (`tools/big_tool`).
Written from a public format description
(<https://github.com/rehan-remade/universal-modder/blob/main/knowledge/games/test-drive-unlimited-2/tdu2-archive-and-container-formats.md>),
no code was taken from any other tool.

**Not yet run on PC retail files.** Tags used here: `[DATA 360]` read from the three `.map` files of the
Xbox 360 version (same engine, other record layout), `[DOC]` stated by the description above and not checked
against PC bytes, `[INF]` inferred.

## `.map`

A regular XMB document (`docs/formats.md`), so its type table describes it `[DATA 360]`:

    Directory { SINT32 Version; UINT64 Hashcodes[]; File Files[] }

* Both arrays have one element per file; `Hashcodes[i]` belongs to `Files[i]`. The hashes are sorted
  ascending in the 360 files `[DATA 360]`; the reader does not rely on it.
* `File` on the 360 is `{ SINT32 UncompressedSize; SINT32 CompressedSize; SINT32 BigfileOffset }` `[DATA 360]`.
  The payloads are compressed. Not supported: the reader refuses such a file by name.
* `File` on the PC is `{ 32-bit size; 64-bit offset }`, 12 bytes `[DOC]`. The reader finds the two fields by
  their integer width in the type table and refuses any other layout, listing the field names it saw.
* Byte order: big endian on the 360 `[DATA 360]`; the description says the PC fields are big endian too but
  asks for a check `[DOC]`. The reader detects it from the header like every XMB, both are tested.
* The names are not stored, only their hashes.

## Path hash

    v = 0xFAC432B10CD5E44A
    for each byte b:  v = ((v << 8) | b) ^ T[v >> 56]     (index taken before the shift)
    hash = v with its two 32-bit halves swapped

`T` is the usual MSB-first CRC table of the polynomial `0x0060034000F0D50B`. The path is lowercase with `/`,
relative to the game root. The constants are `[DOC]`; the way they combine was found by trying the variants
against the one published pair, `euro/bnk/avatar/avatar_face_fx.bnk` = `29EB451710E98BEA`, which is also an entry
of the 360 `bigfile0.map` `[DATA 360]`.

## `.big`

* No header; `offset` counts from the start of the file `[DOC]`.
* Every payload byte is XORed with the repeating key `D7 A8 E2 D4` `[DOC]`.
* The key restarts at each entry `[INF]`: the described extractor unmasks one payload at a time. It only
  matters for entries whose offset is not a multiple of 4; `verify` prints how many there are.

## Checking a real archive

    otdu2_big_tool verify <bigfile_EU_1.big>

Every entry must lie inside the archive, not overlap another one, and each bank (`KNAB` at +8) must state the
entry's size in its header (+0x18). The count of recognised banks / XMB files shows whether the key is right.
