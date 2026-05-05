#ifndef SEMAFOROS_H
#define SEMAFOROS_H


#include "../../utils/include/utils.h"
#include "estructuras.h"
typedef struct{
    int nombre_mutex;
    int valor;
    t_pcb* proceso;
}t_syscall_mutex;

void mutex_lock(t_syscall_mutex* mutex, t_cpu* cpu);

#endif
