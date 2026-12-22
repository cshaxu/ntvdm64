# NTSRV transport

The shared interface lives in [service.idl](../../common/protocol/service.idl).
The RPC runtime authenticates local clients. Check the session and logon
and match the calling process before dispatch. Management calls do not
enroll participants or extend the empty deadline.

Launch uses a kill-on-close job during admission. Prepare the reservation,
admit the worker and duplicate the output before resuming it. A successful
handoff ends job protection. Worker lifetime then belongs to the service.
