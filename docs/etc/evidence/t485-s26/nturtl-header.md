# S26 file43: nturtl.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, public/sdk/inc/nturtl.h.
Nonerror8points/99lines unchanged; no source edit, no excluded arms.
Each single-point original restoration compiled against real RTL x86 and service x64 production flags; current header passes.

| Point | Original line | Removed/added | Concrete evidence |
| --- | ---: | ---: | --- |
| X07581 | 59 | 9/1 | build\t485-s26\nturtl\include\nturtl.h(59): error C2011: '_RTL_CRITICAL_SECTION_DEBUG': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22688): note: see declaration of '_RTL_CRITICAL_SECTION_DEBUG' |
| X07582 | 72 | 14/1 | build\t485-s26\nturtl\include\nturtl.h(72): error C2011: '_RTL_CRITICAL_SECTION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22718): note: see declaration of '_RTL_CRITICAL_SECTION' |
| X07583 | 1113 | 5/1 | build\t485-s26\nturtl\include\nturtl.h(1113): error C2011: '_HEAP_INFORMATION_CLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22753): note: see declaration of '_HEAP_INFORMATION_CLASS' |
| X07584 | 2471 | 13/1 | build\t485-s26\nturtl\include\nturtl.h(2471): error C2011: '_ACTIVATION_CONTEXT_INFO_CLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22818): note: see declaration of '_ACTIVATION_CONTEXT_INFO_CLASS' |
| X07585 | 2496 | 4/1 | build\t485-s26\nturtl\include\nturtl.h(2496): error C2011: '_ACTIVATION_CONTEXT_QUERY_INDEX': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22838): note: see declaration of '_ACTIVATION_CONTEXT_QUERY_INDEX' |
| X07586 | 2556 | 8/1 | build\t485-s26\nturtl\include\nturtl.h(2556): error C2011: '_ASSEMBLY_FILE_DETAILED_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22851): note: see declaration of '_ASSEMBLY_FILE_DETAILED_INFORMATION' |
| X07587 | 2575 | 24/1 | build\t485-s26\nturtl\include\nturtl.h(2575): error C2011: '_ACTIVATION_CONTEXT_ASSEMBLY_DETAILED_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22870): note: see declaration of '_ACTIVATION_CONTEXT_ASSEMBLY_DETAILED_INFORMATION' |
| X07588 | 2602 | 14/1 | build\t485-s26\nturtl\include\nturtl.h(2602): error C2011: '_ACTIVATION_CONTEXT_DETAILED_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(22959): note: see declaration of '_ACTIVATION_CONTEXT_DETAILED_INFORMATION' |

## Disposition

All eight remain pending owner decision. The types are provided by external SDK winnt.h, not duplicate autonomous project declarations; search of compat/common/ntvdm-exe found no duplicate provider. Product nt.h composes the host Windows SDK before these historical declarations. Restoring either original type causes C2011. Removing the SDK provider would require replacing the public host API declaration boundary and does not reduce this file with a smaller adaptation.
All eight original structures/enums conflict with the actual external SDK on both architectures. Host public APIs require these SDK definitions; removing them would require reshaping the shared SDK boundary. No duplicate project-owned definition was found in compat/common/frontend-base/worker-base. No rename, extra guard, copied type or second shim introduced.
Whole-file source unchanged, including original logical line anchors. This is eight evidence-backed pending decisions, not eight restorations. P12 published-package results apply to unchanged product code; this documentation-only classification joins the next delivery. No Full run.
