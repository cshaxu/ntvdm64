#ifndef COMPAT_WORKER_OBSERVATION_H
#define COMPAT_WORKER_OBSERVATION_H

/* Original guest execution thread owns the current direct task. */
unsigned __int64 compat_worker_base_observation_direct(void);

/* Existing default-off observations still used by selected product callers. */
void compat_worker_report_dpmi_mode_state(char const *stage, unsigned long cr0,
    unsigned long cr3, unsigned short cs, unsigned short ip,
    unsigned long ds_base, unsigned long ds_limit);

#endif
