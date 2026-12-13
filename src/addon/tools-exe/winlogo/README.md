# WINLOGO

Native AMD64 offline extraction and validation of Win9x boot artwork.

```
winlogo.exe IO.SYS-or-WINBOOT.SYS NEW-LOGO.SYS
winlogo.exe --bitmap FILE
```

The bitmap mode validates the file directly without writing. Exit 2 means no supported image. Exit 1 covers read, write and ambiguity errors.

The input is read-only and limited to 16 MiB. The output must not exist.
The extractor handles both DS version 0 bitmap chains and CM boot images
containing raw records and DS version 1 compressed records. It decodes up
to 1 MiB per candidate and requires exactly one complete 320x400, 8-bit
BI_RGB bitmap with a 40-byte header and 256 palette entries. For a CM image
the declared bitmap size separates the artwork from surrounding boot data.
Standalone chains retain trailing padding. Ambiguous or invalid input produces
no output.

The DS decoder is adapted from the repository's historical JavaScript fixture (c86e82fbf),
which derives from Jaroslav Hensl's MIT-licensed JHRobotics/patcher9x
pe/ds_decompress.c at b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e.
[License](LICENSE.txt) is retained. No external download or runtime is required.

Build with tools/build-addon.cmd winlogo. Publish through publish-addons;
output is assets/release/winlogo.exe, not a host component or winnt.zip member.
Setup uses only artwork embedded in WINBOOT.SYS. The image is optional.

The historical Win95 fixture now delegates decoding to this tool; it retains
only its input/output identity checks, avoiding a second maintained decoder.

Tests: test/addon/tools-exe/winlogo/verify.mjs is registered in the addon unit
suite. test/integration/private-drives/run-bootlogo.mjs uses the authored
compat95-logo-tests build target to verify actual DOS palette animation and
mode-change vector restoration with supplied Win95/Win98/Me artwork. The setup
media/profile suites cover extraction, deployment and rollback.
