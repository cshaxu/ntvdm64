# T495 S2 SPC486 unit verification receipt

The final checkpoint exercised the complete existing five-lane unit suite.
It used the S1 build from `a37169bea`. Reproduction from CMD after building
the alternate product with `tools\build.cmd x86 spc486`:

```bat
set "NTVDM_UNIT_CPU_PROFILE=spc486"
node test\tools\build\verify-audited-unit-checkpoint.mjs --output-root build\spc486-units
```

Run with a fresh output directory. The x86 CTest, worker-object and WOW32
targets resolve to `build/.ninja/msvc-x86-spc486-release-ccache`. Existing
x64, addon and CPU-independent fixture graphs keep their original inputs.
The run recorded 381 x86, 184 x64 and 32 host executions.

| Lane | Passed | Elapsed seconds |
| --- | ---: | ---: |
| Test support | 32 | 0.182 |
| CTest | 170 | 18.577 |
| Addon | 26 | 37.720 |
| Native contracts | 103 | 35.910 |
| Host objects | 266 | 55.765 |
| Full unit checkpoint | 597 | 110.653 |

Addon and native lanes overlap. The final command exited 0. The complete
case census SHA-256 is
`4A26E9C33BC2509AF1BEFC6C4C6DF871432FEF94CB83DDAD8C0C136E51DB8731`.
This hashes sorted newline-separated JSON tuples of lane, suite or profile,
case, architecture and owning component.

The generated CCPU flags included `/DSPC486`. The SHA-256 of
`obj/ccpu/c_main.obj` was
`A296C122771F5C38BFD2EAE57300FC855CED3BDA193B925CBD602F2C945DEF4B`
before and after the run. The alternate `ccpu-tlb-test.exe` linked
`lin2phy`, `xtrn2phy` and `flush_tlb` from `c_tlb.obj` and passed
all three existing mapping, cache and page-flag checks. Its digest was
`2B11E2B358F971B2FF86A5F62169E662A20C672D37C249D69D551CE8D5592372`.
The alternate `ntvdm.exe` matched the S1 receipt.

The first checkpoint stopped before any host-object case because the
receipt path for three CPU-independent BASE helpers was redirected even
though their fixtures still linked their normal product objects. The
harness now uses those actual object paths. The directed host run then
passed 266 cases, followed by the complete final checkpoint above.

S2 contains no production, mirror, guest or release changes. The default
unit route still selects SPC386. Integration tests, new SPC486 cases and
Windows 98 Setup remain in S3, S4 and S5 respectively.
