# T500 reopened review

[Scope](../../proposals/proposal-addon-host-minimization-001.md).
The [opening inventory](t500-inventory.json) lists worker lookups.
At ce9307b16, 31 lookups include 16 uses of 14 added exports. Of 19
private B1 operations, six is INSIGNIA only. Two and nine are reached by
the temporary 7F80 diagnostic API. Prior usage is not an exemption.

## S7

Reconcile the guest List of Lists with DOSWOWDATA and the actual CDS
layout before removing the host provider. The opening B1/6 path uses
X00106, X00107 and X00109 in demgset.c. Preserve unrelated mappings.
