#ifndef IO_H
#define IO_H

#include "../../utils/include/utils.h"

void obtener_config();

/**
 * @brief Cierra el logger y config
 * @param logger 
 * @param config 
 */
void terminar_programa(t_log* logger, t_config* config);


/**
 * @brief Analiza si recibio bytes de la comunicacion, -1 si esta mal
 * 
 * @param bytes_recibidos 
 * @param respuesta 
 * @param logger 
 * @return int 
 */
int chequeo_respuesta_recv(ssize_t bytes_recibidos, void* respuesta, t_log* logger);


#endif
