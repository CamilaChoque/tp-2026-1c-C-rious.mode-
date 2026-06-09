#ifndef SEMAFOROS_H
#define SEMAFOROS_H


#include "../../utils/include/utils.h"
#include "estructuras.h"
#include "evaluaciones.h"


void mutex_create(t_mutex* pedido);
void mutex_lock(t_mutex* mutex);
void mutex_unlock(t_mutex* mutex);

#endif
