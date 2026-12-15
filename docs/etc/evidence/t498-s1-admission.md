# M0 T498 S1 admission and source survey

On 2026-12-15 the owner confirmed T498 in the independent worktree and
reserved T497 for main. git worktree list and git rev-parse HEAD showed
O:/repos.hobby/ntvdm64 (main) and C:/Users/neko/.codex/worktrees/win9x-drivers/ntvdm64
(codex/win9x-drivers) at 74b06558127fea87d2f9053e3c046faf9886533e.
Git reports the linked checkout under O:/.codex/worktrees/win9x-drivers/ntvdm64.
Main had no active packet and recorded T495 and T496 closed. T497 was
reserved only. Main's queue and task authority remain untouched.

Read src/addon/win95-drv and searched tools, test and src/addon for
lfncmp95, fatcmp95, tmrcmp98 and pdbcmp95 case-insensitively with rg.
Build targets, fixture lists, Setup scripts, machine configuration, unit
and guest tests consume these identities. The [plan](../../proposals/proposal-win9x-driver-consolidation-001.md)
assigns the consumer migration to S10. This is a preliminary inventory.

## Screening method

Scan each ASM from a column-one word label through the next such label,
counting lines matching the first expression below. For C start at a
column-one function signature matching the second expression and count
all matches of the third expression through the next signature. End the
last interval at EOF. Case-insensitive PowerShell line matching, case-sensitive
C token counting. Local labels stay within the enclosing interval.

~~~text
^\s+(?:j(?!mp)\w+|loop\w*)\s
^(?:static )?\w+ (?:WINAPI )?(\w+)\(
\b(if|while|for|case)\b|&&|\|\||\?
~~~

| Input | Region | Matches |
| --- | --- | --- |
| lfncmp95.asm | exec_pm (lines 318–839) | 94 |
| lfncmp95.c | namespace_request / open_request | 54 / 36 |
| fatcmp95.c | FatDispatch / scan / write_sector | 38 / 23 / 23 |
| jft.asm / ios-init.asm | jft_resize / ios_prepare | 34 / 34 |
| ioscmp95.asm / pdbcmp95.asm / rmmcmp95.asm | observe / page_io / exec_int | 28 / 20 / 18 |

These indicators include lexical artifacts and omit indirect branches.
They rank review candidates only. No verified dead code, McCabe baseline,
binary equivalence or guest result is claimed. S2 owns those baseline checks.

Main subsequently admitted T497 S1 at f031dc7d47. The first rebase brings in
its host architecture proposal. Current tracks only the local driver packet.
The upstream delta touched only Current and the T497 proposal, leaving the
survey inputs unchanged.
