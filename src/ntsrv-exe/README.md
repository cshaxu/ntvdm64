# NTSRV

The RPC entry points in main.c authenticate each call and complete it once.
The service owns connections, worker watches, frontend routes and task results.
The client receives duplicated wait handles and typed results.

- opennt/source/service_core.c and worker_registry.c own connection and worker lifetimes.
- frontend_registry.c and lifecycle.c arbitrate I/O handoff and monitor process exit.
- base_service.c and vdm_start.inc implement the DOS and WOW command exchanges.
- native_commands.c tracks native requests through completion.
- management.c and task_observation.c expose live tasks and close requests.

The service never transports video or keyboard data.
