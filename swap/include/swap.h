#ifndef SWAP_H
#define SWAP_H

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

#endif
