# S23 P61 serial host original restoration

File281/429, nt_com.c, X05182-X05188. Pinned XP object
353f7cf871869544bb8f448c33db76c21efa5806. The [point record](s23-host-com-points.json)
preserves original/current hashes and all seven initial points.

Six standalone numeric line directives are eliminated by restoring original
physical layout around nine unchanged original conditional exclusions. No
new condition or functional omission is introduced. The selected source
matches XP outside those exclusions, so original diagnostic positions follow
physical source positions without a second line mapping.

X05186 restores sprintf's original `%d` from `%ld` in the unsupported-baud
error message. Its argument is long. Both long and int use32-bit representation
and calling slots in the selected Windows MSVC ABI. Product compilation uses
/W4 without /WX. The prior format edit has no demonstrated modern-integration
failure to justify retention; an expected type diagnostic is distinguished
from compile failure and actual runtime behavior. Final build verification
remains required; no portability to LP64 is claimed.

Nonexcluded differences7points/8lines become0/0: all seven are restored locally.
Raw differences16points/103lines become18/154 because excluded spans retain
original physical extent. Nine error exclusions are preserved. This is not a
byte-identical file, but it has no remaining nonexcluded adaptation.

Audit281/429;5188ordered+7coupled=5195/7321 initial points examined,
2126 unreviewed. Pending726, approved0. Delivered reduction4475/5148;
local reduction7/8; combined4482/5156. Current non-guest1340 files,
797 byte-identical,990 nonerror-identical,350 different,3813points/41923lines.
Build/publication/targeted tests/commit/push pending; this is not delivery.

## Runtime progress

Cached full build0 and dual publication26 matching hashes completed.
Product8/8 passed on the published package. The additional Win31 enhanced
desktop gate did not start: same-token native preflight recorded private
desktop available, WAV devices0, MIDI devices1, missing mask8. This is an
environment prerequisite failure, not a guest/product verdict. Preserve
build/t485-s23/p61/win31-enhanced/environment.txt and targeted.failure.
Only this unexecuted gate needs retry after audio endpoint restoration;
the eight passing Product gates must not be rerun on unchanged code.

## Delivery verification

Cached full build0; dual26 hashes match. Product8/8 and real Win31 enhanced
desktop/fullscreen roundtrip passed. All3086 source hashes reconciled with
P59 census plus this one-file restoration. Original guest1746 unchanged.
No serial-device behavior beyond existing startup is claimed. Original sprintf
compiled successfully; CRT deprecation warnings remain.
[Receipt](s23-p61-result.json) records final-package identities and gate evidence.
