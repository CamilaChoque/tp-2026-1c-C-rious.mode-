#ifndef SWAP_H
#define SWAP_H

#include "../../utils/include/utils.h"

void obtener_config();
t_log* iniciar_log(void);
int chequeo_respuesta_recv(ssize_t bytes_recibidos, t_log* logger);
int handshake_con_kernel_memory(int socket_kernel_memory, t_log *logger);
void conectar_con_km_handshake(int socket_kernel_memory, char* ip_kernel_memory, char* puerto_kernel_memory, t_log* logger, t_config* config);


#endif
