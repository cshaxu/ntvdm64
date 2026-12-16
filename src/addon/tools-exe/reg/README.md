# REG.EXE

REG is an offline, native AMD64 editor for Windows 3.x registration databases
(SHCC3.10) and Windows 9x registry files (CREG). It reads an input file,
never opens the host registry, and writes a separate new file. Build with
tools/build-addon.cmd reg; the common addon publisher delivers the binary.

Commands:

    REG.EXE list INPUT CURSOR LIMIT [--codepage N]
    REG.EXE batch INPUT OUTPUT CHANGES [--codepage N]
    REG.EXE flags INPUT
    REG.EXE flags INPUT OUTPUT --set 0xMASK
    REG.EXE flags INPUT OUTPUT --clear 0xMASK

Flags reads the 16-bit CREG header field at offset 0x12 and prints its value
after any requested change. Supply one to four hexadecimal digits after 0x.
For example, REG.EXE flags SYSTEM.DAT SYSTEM.NEW --clear 0x40 clears
only bit 0x40 in a new offline copy. Keep the original file as a backup.
Changing flags does not repair a damaged registry.

Masks containing 0x0004 are rejected to preserve the checksum mode. When
enabled, the header checksum is recomputed. SHCC files are unsupported by flags.

List starts at cursor 0 and emits at most LIMIT values, with LIMIT from 1
to 256. Lines are tab-separated ASCII. Byte strings are lowercase hexadecimal:

    HIVE<TAB>sha256<TAB>SHCC or CREG
    ROW<TAB>id<TAB>type<TAB>key-path-hex<TAB>value-name-hex<TAB>value-data-hex
    NEXT<TAB>cursor or END

Paths are relative to the input hive root. An empty value name denotes its
default value. Types are decimal Windows registry type numbers. Data is the
exact stored byte sequence, including any terminating NUL; CREG need not
store one. SHCC has default string values only. The row identifier belongs to
that exact input image, not to a different version of the file. Compare the
HIVE hash on every page if the input might change during enumeration.

The batch file is ASCII with newline-terminated tab-separated records:

    HIVE<TAB>sha256
    SET<TAB>id<TAB>old-type<TAB>new-type<TAB>old-data-hex<TAB>new-data-hex

For example, after enumerating a row whose ID is 123, type is 1 and value
bytes are 6f6c64, this changes it from old to new:

    HIVE<TAB>the-64-hex-digit-hash-from-list
    SET<TAB>123<TAB>1<TAB>1<TAB>6f6c64<TAB>6e6577

Each identifier can occur once. The image hash, old type and old bytes must
match. All records are validated before an output is created, and an existing
output is never overwritten. An empty batch yields a byte-identical copy.
CREG values can change type and can contain arbitrary bytes. SHCC values
must remain type 1 and cannot contain NUL; setting an empty string clears the
key's default value, matching the Win3.x registration API. This interface
updates existing values; it does not create keys or named values.

Names and values stay in the guest's original byte encoding. Select its ANSI
codepage when it differs from the host's default, especially for SHCC hashing;
the same codepage must be used for every page and for the batch. SHCC hashing
uses Windows case mapping and the stored byte representation; the local system's
mapping can differ from a historical guest's language tables. Unsupported or
inconsistent inputs are rejected without modifying the input.
Input and batch files are limited to 256 MiB. A CREG data block may not
grow beyond 64 KiB; trailing free space is reused before growth, and a batch
that still cannot fit is rejected. Files with an unsupported variant or
non-round-trippable case mapping are rejected. Each page parses and hashes
the input afresh, so callers can detect changes between pages.

The implementation is independent. CREG structures were checked against
[libcreg's format research](https://github.com/libyal/libcreg/blob/main/documentation/Windows%209x%20Registry%20File%20(CREG)%20format.asciidoc).
SHCC node fields were checked against the read-only OpenNT win31io.h;
the string heap and bucket rules were checked against installed Windows 3.1
data and read-only inspection of the original guest SHELL.DLL. No original
guest source or binary is incorporated into this utility.
