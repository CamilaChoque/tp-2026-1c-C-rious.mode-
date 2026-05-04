#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include "../../utils/include/utils.h"

typedef enum{
    LIBRE,
    OCUPADO
}disponibilidad;

typedef struct{
    int id;
    disponibilidad estado;
    int socket;
    t_pcb* proceso_actual;
    pthread_t h_quantum;
} t_cpu;

typedef struct{
    int io_id;
    disponibilidad estado;
    int socket_fd;
} t_io;

typedef struct{
    t_cpu* cpu;
    t_pcb* proceso_exec;
}t_cpu_aux;

#endif