#ifndef ADMIN_MUTEX_H
#define ADMIN_MUTEX_H


#include "../include/estructuras.h"

void mutex_create(t_mutex* pedido);
void mutex_lock(t_mutex* pedido);
void mutex_unlock(t_mutex* pedido);

#endif
