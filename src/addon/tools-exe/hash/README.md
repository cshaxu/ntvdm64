# HASH.EXE

`HASH.EXE <file>` prints that file's SHA-256 in uppercase hexadecimal followed
by a newline. It deliberately does not compare a supplied expected value,
read manifests, or make installation decisions; callers such as `SETUP.CMD`
own those policies.

`HASH.EXE --crc32 <file>` prints eight uppercase hex digits for the complete
file (CRC-32/ISO-HDLC). The caller chooses any truncation or decimal encoding.
