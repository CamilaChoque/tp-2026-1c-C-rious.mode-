#ifndef IO_HANDLER_H_
#define IO_HANDLER_H_

#include "../include/estructuras.h"


void *atender_io(void *arg);
void atender_siguiente_en_espera(op_code peticion);


#endif