# WINLOGO

Native AMD64 offline extraction and validation of Win9x boot artwork.

```
winlogo.exe IO.SYS-or-WINBOOT.SYS NEW-LOGO.SYS
winlogo.exe --bitmap SULOGO.SYS
```

The bitmap mode validates the file directly without writing. Exit 2 means no supported image. Exit 1 covers read, write and ambiguity errors.

The input is read-only (maximum16MiB); output must not exist. The tool scans
for DS block chains and requires exactly one complete320x400,8-bit BI_RGB
bitmap with a40-byte DIB header and256-entry palette. It bounds decompression
to1MiB, validates block extents, distances and bitmap lengths, and preserves
the original decoded bytes including legal trailing padding. Invalid or
ambiguous input produces no output. It does not modify DOS code, CABs or BMP
headers, and contains no original artwork or release-specific hash/offset.

The DS decoder is adapted from the repository's historical JavaScript fixture (c86e82fbf),
which derives from Jaroslav Hensl's MIT-licensed JHRobotics/patcher9x
pe/ds_decompress.c at b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e.
[License](LICENSE.txt) is retained. No external download or runtime is required.

Build with tools/build-addon.cmd winlogo. Publish through publish-addons;
output is assets/release/winlogo.exe, not a host component or winnt.zip member.
Setup prefers WINBOOT.SYS and falls back to SULOGO.SYS. Both are optional.

The historical Win95 fixture now delegates decoding to this tool; it retains
only its input/output identity checks, avoiding a second maintained decoder.

Tests: test/addon/tools-exe/winlogo/verify.mjs is registered in the addon unit
suite. test/integration/private-drives/run-bootlogo.mjs uses the authored
compat95-logo-tests build target to verify actual DOS palette animation and
mode-change vector restoration with supplied Win95/Win98/Me artwork. The setup
media/profile suites cover extraction, deployment and rollback.
