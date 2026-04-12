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


#endif
