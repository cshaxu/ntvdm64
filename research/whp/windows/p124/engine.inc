/* One selection per worker. CPU40 owns registers and every simulate frame. */
static void engine_start(void), engine_execute(void), engine_stop(void);
static void engine_reset(int), engine_deadline(unsigned), engine_wake(void);
static int engine_batch(long *);
