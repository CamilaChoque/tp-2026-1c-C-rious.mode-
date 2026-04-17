#ifndef CPU_H
#define CPU_H

#include "../../utils/include/utils.h"

void ObtenerConfig();
void conectar_kernel_scheduler();
void conectar_kernel_memory();

void conectar_memory_stick(char* ip, char* puerto);
void* hilo_de_conexiones_memory_stick(void* argumento);



#endif

