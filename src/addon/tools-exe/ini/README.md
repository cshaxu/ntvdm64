# INI.EXE

Standalone AMD64 generic INI reader/editor. Build with
`tools/build-addon.cmd ini`. It does not know Windows versions, driver names,
installation directories or path-migration rules.

```text
INI.EXE INPUT CANDIDATE insert-after "EXACT LINE" "LINE" ["LINE" ...]
INI.EXE list INPUT [--codepage N]
INI.EXE get INPUT SECTION KEY [--occurrence N] [--codepage N]
INI.EXE INPUT CANDIDATE set SECTION KEY VALUE [--occurrence N] [--codepage N]
INI.EXE INPUT CANDIDATE append SECTION KEY VALUE [--codepage N]
INI.EXE INPUT CANDIDATE delete SECTION KEY [--occurrence N] [--codepage N]
INI.EXE INPUT CANDIDATE comment SECTION KEY [--occurrence N] [--codepage N]
INI.EXE INPUT CANDIDATE uncomment SECTION KEY [--occurrence N] [--codepage N]
```

`insert-after` adds the supplied lines after every exact newline-terminated
match, preserving the input bytes and line endings.

`get` emits the selected value as UTF-8, without an added newline. `list`
emits UTF-8 TSV records: occurrence, active/commented, section, key, value.
Backslash and tab in the last three fields are escaped as `\\` and `\t`.
Occurrences are one-based within a section/key, counting active and commented
entries in file order. `list` includes commented key/value lines beginning
with `;` or `#`; ordinary comments are not entries. Names are case-insensitive.

Without `--occurrence`, `get`, `set` and `delete` select only active entries;
commented settings are not effective configuration. An explicit occurrence can
select a commented entry for inspection or editing without activating it.
`list` and the explicit `comment`/`uncomment` operations retain commented entries.
An unspecified occurrence requires exactly one matching eligible key. Repeated section
headers, ambiguous keys and missing selections fail rather than selecting an
arbitrary record. An empty section name selects entries before the first
header. `append` inserts a new entry immediately after an existing section
header; it permits repeated keys. `delete` removes only the selected line.
`comment`/`uncomment` change only its comment marker and are idempotent.

`set` replaces only the selected value bytes. Leading/trailing spacing,
inline comments, other entries, blank lines, line endings and the original
final-newline state remain intact. A semicolon outside quotes following
whitespace begins an inline comment; other semicolons remain value data.
CRLF, LF and CR line endings are accepted. Append follows the selected
header's ending, using CRLF when there is none. `set` requires an existing
key; use `append` to add a missing key.

File paths use Unicode Windows APIs. Text defaults to the host ANSI code
page; `--codepage` selects a Windows code page. A UTF-8 BOM selects UTF-8 and
is preserved. Unrepresentable written text is rejected without best-fit
substitution. UTF-16 and NUL-containing inputs are rejected. The input limit
is 16 MiB. UTF-8 listing requires valid encoded section/key/value bytes;
untouched standalone comments need not be decoded.

For comma-delimited INF tables, add `--comma-section NAME` to `list` or
`set`. Only the named section is read as key,value rows. Missing sections
list no rows. Malformed active rows fail. The editor changes only the value
of an existing row and preserves the comma, whitespace and comments.

All writes use the same parser and fresh-candidate writer. The input is
read-only, an existing candidate is never overwritten, and a failed new
candidate is removed. The caller decides when to install the candidate.
Exit codes: 0 success, 1 I/O failure, 2 invalid/ambiguous input or arguments.
No profile API or host-registry INI mapping is used.

For example, a migration caller reads `[boot] shell`, calculates the changed
value, then invokes `set boot shell "D:\WIN31\PROGMAN.EXE"`. Driver installation
policy belongs to [DRVCFG.CMD](../../../../tools/common/drvcfg.cmd),
which uses `list`, `set`, `append`, `delete`, `comment` and `uncomment`.

The implementation is project-authored, replacing this component's earlier
business-specific operations. No Microsoft code or guest binary is imported.
[Contract tests](../../../../test/addon/ini/verify.py) exercise actual native
operations, byte preservation, encodings, ambiguity, output protection and
the separate driver's install/select/remove workflow.
