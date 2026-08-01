#ifndef SERVER_H_
#define SERVER_H_

#include <commons/collections/list.h>
#include <commons/log.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/protocolo.h"

void iniciar_servidor_memory_stick();
void atender_cliente(void *modulo);

#endif