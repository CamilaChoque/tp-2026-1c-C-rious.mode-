#ifndef SEMAFOROS_H
#define SEMAFOROS_H


#include "../../utils/include/utils.h"
#include "estructuras.h"
#include "evaluaciones.h"


void mutex_lock(t_syscall_mutex* mutex, t_cpu* cpu);
void mutex_unlock(t_syscall_mutex* mutex);

#endif
