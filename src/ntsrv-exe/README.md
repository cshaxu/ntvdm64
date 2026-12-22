# NTSRV

The local RPC endpoint owns admission, worker and frontend membership,
exclusive I/O grants, retirement and completion. Data flows directly
between the authorized worker and frontend.

- main.c handles typed RPC, identity, handle export and empty-service grace.
- transport checks the caller and starts a reserved worker suspended.
- service_core publishes a connection only after any claimed worker has
  a process watch. Disconnect releases the caller. Worker death belongs
  to the watch and can occur later.
- base_reservation pins the process and holds launch streams. base_service
  dispatches to compat/private/server_vdm.c, the DOS/WOW record owner.
- native_commands owns native request admission, startup and exit results.
- frontend_registry, worker_registry and lifecycle arbitrate I/O and close.
- management and task_observation project live facts for NTMON.

Hold the service lock before provider locks. Never join a wait callback
under the service lock. Check a fresh identity after dropping the lock.
Only the service process owns the global VDM provider.
