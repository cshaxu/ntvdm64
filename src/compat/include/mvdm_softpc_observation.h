#ifndef COMPAT_MVDM_SOFTPC_OBSERVATION_H
#define COMPAT_MVDM_SOFTPC_OBSERVATION_H

/* Existing default-off observations still used by selected product callers. */
void mvdm_softpc_report_dpmi_mode_state(char const *stage, unsigned long cr0,
    unsigned long cr3, unsigned short cs, unsigned short ip,
    unsigned long ds_base, unsigned long ds_limit);

#endif
