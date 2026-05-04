#ifndef IO_H
#define IO_H

#include "../../utils/include/utils.h"

void obtener_config();
t_log* iniciar_log(void);
void inicio_tipo_de_io(char* tipo_io, t_log* logger);

//de conexion_handshake
int chequeo_respuesta_recv(ssize_t bytes_recibidos, t_log* logger);
int handshake_con_kernel_scheduler(int socket_kernel_scheduler, t_log *logger);
void conectar_con_km_handshake(int socket_kernel_scheduler, char* ip_kernel_scheduler, char* puerto_kernel_scheduler, t_log* logger, t_config* config);


#endif
