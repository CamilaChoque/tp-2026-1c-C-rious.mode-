#ifndef SWAP_H
#define SWAP_H

#include "../../utils/include/utils.h"

extern t_config* config;
extern t_log* logger;
extern t_log_level log_level;
extern char* puerto_swap;
extern int socket_kernel_memory;
extern char* ip_kernel_memory;
extern char* puerto_kernel_memory;
extern char* path_archivo;
extern int tamanio_archivo;
extern int tamanio_bloque;

void obtener_config();
t_log* iniciar_log();
int chequeo_respuesta_recv(ssize_t bytes_recibidos);
int handshake_con_kernel_memory(int socket_kernel_memory);
int conectar_con_km_handshake(char* ip_kernel_memory, char* puerto_kernel_memory);


#endif
