#ifndef KERNEL_SCHEDULER_HANDLER_H_
#define KERNEL_SCHEDULER_HANDLER_H_

#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include "ciclo_instruccion.h"

extern t_log *logger;

void kernel_scheduler_handler(void *argumento);

#endif /* KERNEL_SCHEDULER_HANDLER_H_ */