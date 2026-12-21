#pragma once
unsigned char *host_sas_init(unsigned long);
unsigned char *host_sas_term(void);
void host_simulate(void);
void LIM_b_write(unsigned long);
void LIM_w_write(unsigned long);
void sas_overwrite_memory(unsigned long, unsigned long);
