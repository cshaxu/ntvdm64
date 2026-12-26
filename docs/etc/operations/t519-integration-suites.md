# Integration suite work plan

[Current](../../states/CURRENT.md) controls admission. The owner approved
the following order and requires all host build and test assets under the
checkout build tree or O:/tmp/n64. No update to host binaries in the audit.

| Stage | Work and exit condition |
| --- | --- |
| S1 | Parallel audit of entry points, arguments, distinct assertions, resources and times. Pack and verify evidence, move fixtures and retire system-drive output paths. Present the plan before changing the suites. |
| S2 | One machine-readable case inventory with dependencies, profiles, layers and exclusive resources. Split mixed gates without dropping joint assertions. Test selection and exclusion reasons. |
| S3 | Route test.cmd and delivery.cmd through the same small, medium, large and targeted plans. Preserve layer scopes, dependency checks, retry rules, release checks and one commit per delivery. |
| S4 | Promote independent functional cases, preserve variants, reconcile qualified aliases and separate installation, hardware, diagnostics and performance. Publish every unsupported case explicitly. |
| S5 | Instrument real bottlenecks. Reduce probe startups and repeat staging. Schedule only proven independent work and compare equal coverage at fixed inputs. |
| S6 | Validate all three entry points, cross-check receipts and update execution, test, code and architecture rules. Establish the next performance baseline and close after delivery. |

The proposed small suite keeps the existing small checks. Medium adds all
non-9x functional integration cases. Large adds all 9x functional integration
cases. Installation of Windows 9x stays a separate qualification. A cold
launch, a reused service, two DOS kernels or two CPU models are different
when their assertions exercise different paths. Missing prerequisites must
not convert a required case into a successful result.
