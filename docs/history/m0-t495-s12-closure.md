# M0 T495 S12 closure: interrupt TSS stack pointer

The owner admitted the audited c_intr.c correction and real-instruction
regression, then explicitly replaced Large with Small delivery: full cached
build, dual publication, all units, commit, push. No integration test was run.
The owner also defined Medium as Small plus targeted integration, and Large
as Small plus full integration. Execution rules and CONTRIBUTING are aligned.

Baseline26fb12a10; read-only SoftPC referencea79c6ccf. The single production
edit changes set_current_SP(new_sp) to SET_ESP(new_sp). CALLF was already
correct; IRET/RETF and ordinary stack-width operations remain unchanged.
No new helper, ABI, addon, guest instruction change or installation mutation.

The existing CPU unit now executes INT80 through the real decoder. Both TSS
widths, both gate widths and both destination SS.B values cover success,
nonpresent target stack and insufficient stack space. All five stack-frame
items and full ESP are asserted independently of the address-width choice.
Original-code controls fail four SS.B=0 cases per CPU; final code passes72/72
stack assertions per profile. The complete maintained unit checkpoint passes
866/866, including both SPC386 and SPC486 selections.

Full cached tools/build.cmd passes. Package0E250990-6006-4B9B-93B0-F9C30BA420F5
is published to assets/release and O:/WINNT/system32; all26 hashes match.
Only ntvdm.exe's raw build input changes. Mirror delta+1 point/+2 changed
lines; total1418 non-guest files,857 byte-identical,1149 non-error-identical,
269 different,3936 points/35927 changed lines. Original guest1746/1746 exact.

[Evidence](../etc/evidence/t495-s12-tss-interrupt.md) retains baseline failures,
final unit receipts, source identity, census and publication. Initial invalid
fixture/staging attempts are disclosed there. No Full, desktop, V86/error-code,
page-fault or installation success is inferred. T495 remains open; S12 closes
under the owner's explicit unit-only acceptance scope. Owned temporary copies
are removed after preserving evidence; shared compiler caches are retained.
