#ifndef SEMAFOROS_H
#define SEMAFOROS_H


#include "../../utils/include/utils.h"

typedef struct{
    int nombre_mutex;
    int valor;
    t_pcb* proceso;
}t_syscall_mutex;


#endif
