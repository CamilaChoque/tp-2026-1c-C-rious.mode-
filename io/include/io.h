#ifndef IO_H
#define IO_H

#include "../../utils/include/utils.h"

void obtener_config();


/**
 * @brief Analiza si recibio bytes de la comunicacion, -1 si esta mal
 * 
 * @param bytes_recibidos 
 * @param respuesta 
 * @param logger 
 * @return int 
 */
int chequeo_respuesta_recv(ssize_t bytes_recibidos, t_log* logger);

/**
 * @brief hace el hanshake, -1 si da error, 1 si esta bien
 * 
 * @param socket_kernel_scheduler 
 * @param logger 
 * @return int 
 */
int handshake_con_kernel_scheduler(int socket_kernel_scheduler, t_log *logger);

#endif
