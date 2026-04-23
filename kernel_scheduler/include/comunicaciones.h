#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "procesos.h"
typedef enum{
    LIBRE,
    OCUPADO
}disponibilidad;
typedef struct{
    int cpu_id;
    disponibilidad estado;
    int socket_fd;
} t_cpu;

typedef struct{
    int fd;
    char* tipo;
} t_io;
//Esto es para hacer una lista con los modulos conectados, implementar mas adelante.

extern int socket_cpu;
extern int socket_io;

void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);
void aceptar_conexion(int socket_cliente);


#endif