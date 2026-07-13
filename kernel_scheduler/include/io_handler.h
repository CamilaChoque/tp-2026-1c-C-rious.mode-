#ifndef IO_HANDLER_H_
#define IO_HANDLER_H_

#include "../include/estructuras.h"


void *atender_io(void *arg);
void liberar_io(t_io *io_actual);
void atender_siguiente_en_espera(t_io *io_actual);
void restaurar_proceso_consumidor(t_pcb *proceso_consumidor);

#endif