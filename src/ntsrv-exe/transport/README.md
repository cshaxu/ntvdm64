# Transport

rpc_security.c authenticates the local caller. worker_spawn.c starts the selected
worker and returns its process to the service. The service owns registration,
reuse and retirement. Frontend admission checks use frontend_admission.h.
