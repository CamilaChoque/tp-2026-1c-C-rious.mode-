#ifndef IO_HANDLER_H_
#define IO_HANDLER_H_

#include "../include/comunicaciones.h"

//extern bool hay_corrupcion;
/*extern bool ks_activo;
extern pthread_mutex_t mtx_ks_activo;*/
void *atender_io(void *arg);
void liberar_io(t_io *io_actual);
void atender_siguiente_en_espera(t_io *io_actual);
t_pedido_km *armar_pedido(uint32_t pid_obtenido, char* texto_recibido ,t_pcb *proceso_encontrado);

#endif