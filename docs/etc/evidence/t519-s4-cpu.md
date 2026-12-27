# T519 S4 CPU replay audit

The retained delivery-0 plan lists 404 alternate CPU cases across 63 x86
images. The reviewed pair set below contains 51 cases in 43 programs.
These names record candidates only. Execution still requires successful
primary evidence. The checkpoint retains both CPU identities.

The two catalogs use the same named cases, input arguments, expected exits
and markers on both CPUs for these rows. None is the conditional SPC486
instruction or protection witness. Keep both builds, per-profile compiler
checks, map assertions and input verification. Compare fresh complete PE
images, normalizing only the COFF timestamp and its matching copy in the
single debug directory entry. A changed payload, additional variant or
unreviewed case still runs independently. Never share integration runs.
The digest below identifies the observed timestamp-normalized bytes for
this audit. The runner does not pin these hashes.

| Worker | Catalog and case | SHA256 |
| --- | --- | --- |
| basesrv-reservation-test | ntsrv-state-units/basesrv-reservation-test | 7c3dd05da47ad547ad0795c7e775405dc8f09ea6267e0f33ab1dd5f409a0736a |
| ccpu-bit-native-oracle | ccpu-bit-matrix/ccpu-bit-native-oracle | f01d22ecf8dbdb18a69ed41a27bddfb94cc2544d0598c1a3859ecaebb7228d57 |
| ccpu-debug-match-test | ccpu-debug-context/ccpu-debug-match-test | 82d16297798ea21c3a487412eb284e4d0a5381f7b6911d2e0294d6f41c8373fa |
| ccpu-neg64 | ccpu-neg64/ccpu-neg64, ccpu-neg64/neg64-reject-wrong-oracle | 6b1c4275d368490ec0e318b99dd6206dfb1e1972b64bd7de2d345b288cfd620e |
| cmd-svc-probe | command-dos-units/cmd-svc-probe | a10e21f3dfaf6b7658be4274bf2493e7885db33b975e48840db9696415ce4e66 |
| command-initialization-fixture | command-initialization/command-initialization-fixture | 84dd15ee2a5b6dded6d0dcf4a91f149e3294c0293f6fccde9fd4154a4f593f49 |
| cpu40-descriptor-domain-fixture | cpu40-descriptor-domain/cpu40-descriptor-domain-fixture | 3d9817e2ae757dbfc0980b25d52a98bf0df05aa4d48522c5b6f7664b44f4fea5 |
| debugger-segment-notice-test | debugger-segment-notice/debugger-segment-notice-test | ec2421181df46e28f4fb4da16164dfd4b8b34af6ed42e534683f2c3db818a698 |
| dos-observation-fixture | ntsrv-state-units/dos-observation-fixture | bf817d5199e1ea1e39b23c8f6a39bf98ca505b62837b08b48162a049c6ca471c |
| dpmi-swint-selected | dpmi-swint-selected/dpmi-swint-selected, dpmi-swint-selected/wow-signature-mode, dpmi-swint-selected/pm-fault-failure, dpmi-swint-selected/pm-fault-vector14, dpmi-swint-selected/hardware-owner, dpmi-swint-selected/monitor-tib-layout | c9e05055ce839e774c227d65d7609c60759c4868769180fc453e64cb81e56e78 |
| environment-projection-fixture | vdm-environment-projection/environment-projection-fixture | ebd33b1b95d4c4abec581be259abc591cb6842921f7e0067643e561d22a30b28 |
| fm_service_fixture | fm-service-unit/fm_service_fixture | 22c86388e97fceecca7493ea249913da99788d70af62610ce6aba57367841f4a |
| gfi-object-contract | softpc-provider-units/gfi-object-contract | 02cf370cd70655eab4d6596e9434628b0b4ce33ac331201909c2b10350772c7b |
| ios-object-contract | softpc-provider-units/ios-object-contract | c7852d2cd2c03779fc5cc489b7dc1472646569dbf09799bb04d4721bba1750c4 |
| keycode-object-contract | softpc-provider-boundaries/keycode-boundary, softpc-provider-units/keycode-object-contract | 7c12d914fbead74df4be4623e64342420e963a993973914f36450639c2c3e9ca |
| native-service-layout-test | ntsrv-state-units/native-service-layout-test | be7ae198dc3147e92b0105354eceabdfc9b5576456b5e4c35cb2462e35af90c2 |
| netlib-packstr | netlib-packstr/result | 20e0d186490c34043bee1ae9cf911088eadf62a13332497e699ceb126e74e7dd |
| niddb-no-retry | niddb-no-retry/niddb-no-retry | ea28436f745b7daab59660800249509db8201cfee63aaf8823aeb1d4a3d250d9 |
| niddb-object-contract | softpc-provider-units/niddb-object-contract | 33fb5d4c14f914017c6ab67e00f63d7e81663bc4dc6e87f83924085423fc8cb9 |
| nls-object-contract | softpc-provider-units/nls-object-contract | aa636edbfca2e63dce38bdca506e2d36071d75e6c8c7b0dfb8cb20839382842f |
| oem-support-fixture | oem-support-unit/oem-support-fixture | 70a6a5294eada3d1db1442bdb1ce6d0c190249f250c8a580326443d823455d2a |
| oemuni-pif-caller-fixture | oem-bounded-units/pif-caller, oem-bounded-units/pif-caller-long | 9913ecad3d5beb3ad88bc8ebb0cb2dfda103f7269c3187eb9d379bdcc0422f41 |
| oemuni-pif-fault-fixture | oem-bounded-units/oemuni-pif-fault-fixture | 6fcfab0502820b3b51720658cd8a65b5199c237a7d26c228a80b5e4fe9f4689e |
| oemuni-pif-parser-fixture | oem-bounded-units/oemuni-pif-parser-fixture | 53d717f6ac8dc40d1ee8b8e5f4f4ea9e2c93d09c48e651670a41596cb9cce967 |
| pit2-gate | pit2-gate/pit2-gate | 10f7af6adfbcc3819e2d036e288b114b3d3d537acc616444a28367d4c0db5d5d |
| planar-object | planar-painter/normal | aa892477512a89df2236661356da039bbabc24416b96460a4eca9a6313a52676 |
| qevnt-object-contract | softpc-provider-units/qevnt-object-contract | faf1ab913d3bb647e418cabf9420eab5378def13f33d4f25ebcd1b4185277b01 |
| rap-conversion-test | rap-conversion-unit/rap-conversion-test | b49c4939c95be237015a9f62e4223e9e2f9ce768b72530f96abd7559ec4eeb8c |
| remote-computer-name-test | redirector-remote-name/remote-computer-name-test | 1eefbc9f629d814e93c8124a44459125888a9c6b114e63e731dc4be8ee4fde60 |
| rtl-x86-fixture | rtl-native-x86/rtl-x86-fixture | 8f69db2fd13b307cf05ec9aebe51130f222df179db5913327ecd54da99216f52 |
| run16-broker-bootstrap-test | run16-broker-bootstrap/run16-broker-bootstrap-test | 50b801c758632b39dd1055f7f08913f53d52f16adc6c86fe401a3da16345d6b8 |
| s45-cmdkeyb-shadow-fixture | command-keyboard-shadow/s45-cmdkeyb-shadow-fixture | 2ca967c0a46689aa8bf3f4121b9dd576cca5a096582feb00e363b7d6379bc74d |
| server-enum-test | redirector-server-enum/server-enum-test | 92ad40f2007a919b77bf77b11fdc806a5903b007bfe15dee672be190f8667566 |
| softpc-delay-heartbeat | host-thread-boundaries/softpc-delay-heartbeat | ccec2d2e1f8f5644d4d1ff7727e2b5c414e66094cbefd99c78f27a4aa9156607 |
| softpc-ica-lock | host-thread-boundaries/softpc-ica-lock | 21ba6bd02cf1fad77516baab490a16cf28a8611e19ceb1f5939b01a6257f6eba |
| softpc-text-video-test | softpc-text-video/softpc-text-video-test | 17ca45e7963acf501abb196af6283523b4ef67dcc57f833664063d20b70c58b4 |
| sound-midi | sound-midi/sound-midi | 53108f687c7a77d842f2415a3e7eff973f5579c91b4b14e3f11527978b432ce9 |
| umb-object-contract | softpc-provider-units/umb-object-contract | df91f6154048b80f8e83f8c0adcfa41c8f8bc43b30758c4a80aceb17fe358a66 |
| vdd-object-contract | softpc-provider-units/vdd-object-contract | 1f84360d8b31dff1f496dcabda04f61ff17771de1608a6484eb532e591537b83 |
| video7-packed-painter | video7-packed-painter/video7-packed-painter | 46eb1743401c7b2c42f1ba7e01d99aff76e62895d322d291f2db30b3402c3938 |
| x87-layout-fixture | x87-layout-unit/x87-layout-fixture | 191d8076fddbe38db0b0357633dd60b14fa9735bb756bec5c31bad82e9f23f2d |
| xms-allocation-fixture | xms-allocation/xms-allocation-fixture | 3b34bb0479fdf98a19d7d1939fb0b4e30c3c9e32925500d9c85d2c32dcc87cb9 |
| xms-move-fixture | xms-move/xms-move-fixture | 8d430af333ff515a653228fcbbb23c7df209a66b0d2236f3f558a9c99ce8c9af |
