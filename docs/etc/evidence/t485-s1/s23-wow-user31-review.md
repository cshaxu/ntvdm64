# S23 P99 USER31 review

Ordered file421: src/mvdm-host/wow32/wuser31.c. XP blob
32c4749c8cd844a01cdfebf4bd8b611ebebb6aa0, SHA256
767f82e4582faa3b280981271eb30a0361cfb4ef8947a6c4c48e17b468aebf88.
Complete original selected source restored: nonerror3points/4lines to0/0.
Raw5/18 to2/24: two original DEBUG branch exclusions remain, with original
line-count padding; raw line growth is confined to these proved exclusions.
No new condition, algorithm, state or guest change.

## Every initial point

- X07284: original GetDCEx restored. The removed wow_native_GetDCEx wrapper
  mapped a short HWND then performed scheduler/publication handoff. The
  original HWND32 already supplies the native API's short USER carrier;
  HRGN32 and GETHDC16 preserve the distinct GDI alias mapping. The original
  StoreDC still records task/window ownership. No private USER window
  layout is passed to GetDCEx and the operation does not create a window.
  Existing wow_page_domain_fixture.c calls the actual compiled WU32GetDCEx
  at ordinary DCX_CACHE and DCX_INTERSECTRGN paths, verifies WindowFromDC,
  and releases through original CacheReleasedDC/FreeCachedDCs. It retires
  its region alias separately; failure does not transfer region ownership.
  This production-thunk test must pass after restoration; an earlier wrapper
  pass is not evidence for the new code. Native GetDC evidence from P98
  is context only, not substituted as proof for GetDCEx.
- X07285/X07286: two independent #line fragments removed after restoring
  original-length excluded layout. Original DEBUG boundaries and #error
  are retained; all equal selected nonblank lines have original mapping.

## Delivery state

Cached full build0,dual26,production WU32GetDCEx/CCPU ordinary and clipped DC
lifecycle checks, and final-package Product8/8 passed. The actual compiled
original thunk handles short HWND and region alias; original cache release
remains exercised. [Receipt](s23-p99-result.json) embeds the fixture output.
No residual nonerror adaptation in this file. No guest modification.
421/429 reviewed and delivered;8 unreviewed. Initial7286/7321 points examined,
35 unreviewed; pending1344 unchanged. Cumulative reduction6029points/7719lines.
Global1340files,798byte-identical,1061nonerror-identical,279different,
2267points/39362lines (deleted32348/added7014); batch-3points/-4lines.
Last Full420 remains P98; next Full is the S23 closure.
