# NLSSET.COM

`NLSSET country codepage` accepts exactly two decimal numbers in the range
1 through 65535. It sets DOS country and active codepage with INT 21h
38FFh and 6602h and verifies them with 3800h and 6601h. The original
NLSFUNC must already be resident and supplies the tables from COUNTRY.SYS.
The system codepage stays unchanged.

Exit status is 0 on success, 64 for invalid arguments and 1 for missing
NLSFUNC, a DOS service failure or a readback mismatch. The tool exits
without starting any other program or staying resident.

Build with `tools/build-addon.cmd nlsset`.
