# File69: hdata.c

Pinned XP SP1 Source/XPSP1/NT/windows/core/ntuser/client/hdata.c.
The existing2points/465lines remain unchanged. No new exclusion condition,
source replacement, copied algorithm or private DDE state is introduced.

## X07789: nine omitted complete functions, original lines15-475

| Unit (original entry line) | Required original owner |
| --- | --- |
| DdeCreateDataHandle27 | ValidateInstance, instance error state, DDE critical section, InternalCreateDataHandle |
| InternalCreateDataHandle96 | DDEMLDATA allocation plus CreateHandle with the originating instance number |
| DdeAddData170 | ValidateCHandle and PciiFromHandle before changing the backing data allocation |
| DdeGetData240 | Same handle/instance validation and instance error storage before copying data |
| DdeAccessData312 | Same private handle lookup before returning the backing allocation address |
| DdeUnaccessData356 | ValidateCHandle before unlocking its private backing allocation |
| DdeFreeDataHandle390 | Private flags/handle validation and InternalFreeDataHandle |
| InternalFreeDataHandle428 | ValidateCHandle, private flags, DDEMLFree and DestroyHandle |
| ApplyFreeDataHandle463 | Original DDE critical-section contract and InternalFreeDataHandle |

This is not justified by lack of callers. The pinned ddemlcli.h defines
HTYPE_DATA_HANDLE6, DDEMLDATA, CL_INSTANCE_INFO and EnterDDECrit using
gcsDDEML. The nine functions all interpret the same private DDEML namespace;
none is an independent raw-HGLOBAL utility. Modern USER exposes its public
DDEML APIs, not access to that original namespace. Registering another XP
instance/handle table would be another service owner, not a declaration fix
or an equivalent interpretation of a native HDDEDATA.

The actual x86 host probe resolved all six public DDEML APIs, resolved none
of CreateHandle/ValidateCHandle/DestroyHandle/PciiFromHandle or the two
Internal*DataHandle providers, and successfully initialized DDEML, created
four bytes, read them back and freed/uninitialized the native instance.
See build/t485-s26/p28/dde-owner.c, dde-owner.log and dde-owner.exit0.
The full-original-body compile experiment, retaining the current data ABI
binding and empty retail FUNCLOG instrumentation, fails on the private
instance/data types and service contract (hdata-compile.exit2). That compile
failure alone is not the ownership proof; the pinned declarations and
native-provider probe distinguish the private namespace from the exposed
host capability. No C2491/import-definition failure is claimed.

The retained FreeDDEData is deliberately different: it operates on a
wire-data HGLOBAL and GDI objects, not an HDDEDATA registry entry. C clglobal
publishes its address through pfnFreeDDEData; original WOW wumsg.c consumes
that registration at its DDE cleanup sites. CopyBitmap, CopyPalette and
CopyDDEData also remain original even where no current caller was found.

## X07788: include boundary

wow_dde_data_bindings.h supplies the published DDE_DATA layout, retail
assertion and allocation/lock/DC API bindings for those retained functions;
w32w64.h supplies the original pointer-conversion definitions. Restoring the
original precomp spelling alone cannot import USER's private DDEML product
environment. The two explicit includes expose the actual narrow boundary;
creating another wrapper solely to hide this difference is not a smaller
implementation. The retained function bodies are unchanged original text.

## Disposition and verification

Both points remain pending owner decision with this per-unit evidence.
There is no source edit to hdata.c and no claim that XP DDEML internals were
ported. The existing P27 original-DDE-free fixture passed with this exact
source hash; the additional native-owner probe is supplemental evidence,
not a guest DDE round-trip acceptance test. No product rebuild is required
solely for this unchanged-file classification.
