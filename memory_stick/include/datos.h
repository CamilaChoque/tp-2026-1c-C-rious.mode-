#ifndef DATOS_H_
#define DATOS_H_

#include "../../utils/include/serializacion.h"
#include "configuraciones.h"

extern void *g_memory;
extern t_configuraciones *configuraciones;
extern pthread_mutex_t mx_memoria;

void leer_datos(int socket);
void escribir_datos(int socket);

#endif