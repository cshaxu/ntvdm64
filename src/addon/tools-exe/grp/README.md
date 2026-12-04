# GRP.EXE

Project-authored AMD64 reader/editor for supported Windows Program Manager PMCC
files. Build using `tools/build-addon.cmd grp`.

```text
GRP.EXE count FILE
GRP.EXE get FILE ITEM name|program|icon|directory [--codepage N]
GRP.EXE set FILE ITEM name|program|icon|directory VALUE [--codepage N]
GRP.EXE show FILE
```

ITEM is a one-based slot index; `count` includes empty slots. Empty slots retain
their indices, `get` returns an empty line, `set` rejects them, and `show` skips
them. `get` also returns an empty line for an absent icon or
working-directory tag; setting a directory requires an existing tag. `show`
lists program fields as `ITEMn=value`. Text defaults to the host ANSI code
page. Output is UTF-8 and unrepresentable writes fail. The writer preserves
other records and updates offsets and checksum. An unchanged value leaves the
file byte-identical. The caller selects fields and calculates values; the tool
does not select files, infer installation paths or replace root prefixes.
