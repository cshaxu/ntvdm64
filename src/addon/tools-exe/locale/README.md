# LOCALE.EXE

Native AMD64 utility: `LOCALE.EXE LCID` prints the default country number for
an explicitly named, eight-hex-digit Windows locale. It uses the original
GetLocaleInfo contract with LOCALE_IDEFAULTCOUNTRY and LOCALE_NOUSEROVERRIDE.
It never chooses the host user/system default, changes regional settings, or
reads a Windows installation. Default, neutral, unavailable and malformed
identifiers are rejected. Host locale databases can differ across versions;
DOS COUNTRY.SYS remains the authority for supported country/codepage pairs.
Exit0 succeeds,64 rejects syntax,2 rejects an unsupported locale,1 reports
output failure. Build: `tools/build-addon.cmd locale`.
