Windows 3.0 Setup package

Run APPLY.CMD on an original media copy, then PATCH\SETUP.CMD.
KRNLEXEC.SYS and SFTCON.SYS are loaded for Setup and installed startup.
All Windows kernel files stay unchanged, including NE headers.
Only the mouse driver is replaced with an adjacent .BAK recovery copy.
Use the matching UNAPPLY.CMD to restore it. Unapply an older package with
its own tools before using this version; no old kernel-patch migration is performed.
See README.md and the krnlexec-sys README for verification limits.
