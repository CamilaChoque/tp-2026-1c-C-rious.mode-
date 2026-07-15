#ifndef ADMIN_MUTEX_H
#define ADMIN_MUTEX_H


#include "../include/estructuras.h"

void mutex_create(t_mutex* pedido);
void mutex_lock(t_mutex* pedido);
void mutex_unlock(t_mutex* pedido);

void aplicar_herencia_prioridades(t_pcb *proceso_del_mutex, t_pcb *proceso_solicitante); //se encarga de aplicar herencia si es necesario
void guardar_prioridad_original(t_pcb *proceso);
void cambiar_prioridad(t_pcb *proceso_actual, uint8_t prioridad_nueva);
t_mutex *existe_mutex(t_mutex *pedido);

#endif
