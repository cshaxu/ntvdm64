#pragma once
/* CPU40 owns this optional binding in the x64 research build. */
struct cpu_backend {
    void (*execute)(void (*interpret)(long));
    void (*reset)(void);
    void (*wake)(void);
    void (*deadline)(unsigned);
    int (*batch)(long *, const unsigned char *);
};
extern const struct cpu_backend *c_cpu_backend;
extern volatile unsigned long cpu_interrupt_map;
extern int c_cpu_take_event(unsigned long);
