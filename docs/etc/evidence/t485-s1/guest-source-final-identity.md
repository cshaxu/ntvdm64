# Guest source identity reconciliation

Question: after G001-G097 source migration, does the entire tracked guest
mirror retain the fixed XP originals, including files outside directory-only
counts? Does the SP3 editor mismatch imply a non-original runtime editor?

## Inputs and procedure

[Receipt](guest-source-final-identity.json) pins inspected HEAD, guest subtree,
XP commit and archive SHA256. Enumerate `git ls-files src/mvdm-guest`, map each
relative path to `Source/XPSP1/NT/base/mvdm/` in the fixed XP commit, and read
original blobs through `git cat-file --batch`. Compare raw bytes, without
newline normalization or excluded-region masking. The local guest subtree
object is `8f6a1cf51e10cce968912efec0df1d8bfd32ebee`.

Independent execution evidence is in build/t485-s19/source-final. The first
summary attempt failed on differing historical ledger JSON shapes after the
raw-source check; the corrected attempt completed. This was an audit-script
error, not a source or product failure. The final census uses tracked files,
not the historical directory ledger as its population.

## Observations

All 1,746 tracked guest files exist at the same XP relative path and equal
its original bytes. Missing paths: zero. Different files: zero. Consequently
both raw and non-excluded guest mirror differences are zero. This includes
source, build metadata and any original binary objects in the tracked tree;
it does not mean that all are selected or executed by the product.

The archive EDIT.COM, EDIT.HLP, QBASIC.EXE and QBASIC.HLP are also byte-exact
matches to the fixed SP1 `dos/v86/cmd/qbasic` originals. Their individual
hashes are in the receipt. Comparing only against SP3 EDIT.CO_ would give a
misleading mismatch: the approved SP1 editor/interpreter pair is unchanged.
No guest was patched or rebuilt; no archive or product changed in this audit.

## Limits and follow-up

This proves source and these four archive identities, not execution of every
guest capability. Existing [P7](g096-g097.md) and [P6](g091-g095.md) receipts
remain the actual delivery/test evidence. It does not add a Full pass.
[G079](g079.md) still lacks an admitted XP RASAPI16 original; [G093](g093.md)
still requires WINOLDAP.MOD archive admission and actual launch/return
verification. Neither is counted fully delivered. S20 package/capability
obligations remain. Runtime faults must be resolved in the host while retaining
original XP guest binary bytes.
