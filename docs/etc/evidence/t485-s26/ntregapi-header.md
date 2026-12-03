# S26 file41: ntregapi.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, public/sdk/inc/ntregapi.h.
Nonerror6points/20lines unchanged; no source edit, no excluded arms.
Each single-point original restoration compiled against real WOW32 production flags; current header passes.

| Point | Original line | Removed/added | Concrete evidence |
| --- | ---: | ---: | --- |
| X07554 | 255 | 4/1 | build\t485-s26\ntregapi\include\ntregapi.h(255): error C2011: '_KEY_SET_INFORMATION_CLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(549): note: see declaration of '_KEY_SET_INFORMATION_CLASS' |
| X07555 | 294 | 6/1 | build\t485-s26\ntregapi\include\ntregapi.h(294): error C2011: '_KEY_VALUE_ENTRY': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(526): note: see declaration of '_KEY_VALUE_ENTRY' |
| X07556 | 417 | 1/1 | build\t485-s26\ntregapi\include\ntregapi.h(420): error C2375: 'NtNotifyChangeMultipleKeys': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(506): note: see declaration of 'NtNotifyChangeMultipleKeys' |
| X07557 | 484 | 1/1 | build\t485-s26\ntregapi\include\ntregapi.h(487): error C2375: 'NtQueryMultipleValueKey': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(535): note: see declaration of 'NtQueryMultipleValueKey' |
| X07558 | 505 | 1/1 | build\t485-s26\ntregapi\include\ntregapi.h(508): error C2375: 'NtRenameKey': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(494): note: see declaration of 'NtRenameKey' |
| X07559 | 590 | 1/1 | build\t485-s26\ntregapi\include\ntregapi.h(593): error C2375: 'NtSetInformationKey': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(561): note: see declaration of 'NtSetInformationKey' |

## Disposition

All six remain pending owner decision. The types are provided by external SDK winternl.h, not duplicate autonomous project declarations; search of compat/common/ntvdm-exe found no duplicate provider. Product nt.h composes the host Windows SDK before these historical declarations. Restoring either original type causes C2011. Removing the SDK provider would require replacing the public host API declaration boundary and does not reduce this file with a smaller adaptation.
Four original API signatures are already intact. Only NTSYSCALLAPI is replaced by its next original #line: restoring that import modifier causes C2375 against the real SDK declaration. Further local reduction would require disabling/renaming SDK declarations or global import semantics, shifting complexity and affecting other providers. No such shim or new conditional introduced.
Whole-file source unchanged, including original logical line anchors. This is six evidence-backed pending decisions, not six restorations. P11 published-package results apply to unchanged product code; this documentation-only classification joins the next delivery. No Full run.
