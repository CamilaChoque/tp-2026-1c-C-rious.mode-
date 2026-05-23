#ifndef SEMAFOROS_H
#define SEMAFOROS_H


#include "../../utils/include/utils.h"
#include "estructuras.h"
#include "evaluaciones.h"


void mutex_create(char* nombre_recibido,t_pcb* proceso);
void mutex_lock(t_mutex* mutex, t_cpu* cpu);
void mutex_unlock(t_mutex* mutex);

#endif
