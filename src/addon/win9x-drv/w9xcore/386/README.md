# W9XCORE.386

One static DDB owns the [RMM](rmm.md), [IOS](ios.md) and [CurrentPDB](pdb.md) handlers. The real-mode reservation precedes critical initialization. Query device 7FE3h with EAX 7FE1h for RMM, 7FE2h for IOS or zero for PDB.
