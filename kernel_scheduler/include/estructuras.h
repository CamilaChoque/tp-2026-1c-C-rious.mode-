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

typedef struct {
    char* nombre;
    bool habilitado; //Esto podria ser un boole?
    t_pcb* proceso_asignado;
    t_list* bloqueados; // Procesos esperando este mutex
} t_mutex;
typedef struct{
    int io_id;
    disponibilidad estado;
    int socket_fd;
    t_pcb* proceso_actual;
} t_io;



extern t_list* lista_global_mutex; // Se debe inizializar en la funcion inicializar()

#endif