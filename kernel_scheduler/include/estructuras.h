#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include "../include/config_kernel_scheduler.h" 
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
    pthread_mutex_t mtx_cpu;
    bool causante_compactacion;
    bool desalojado;
    pthread_t hilo_propio;
} t_cpu;

typedef struct {
    t_pcb *proceso_actual;
    char* nombre;
    bool habilitado;
    t_queue* bloqueados; // Procesos esperando este mutex
} t_mutex;
typedef struct{
    op_code tipo;
    disponibilidad estado;
    int socket_fd;
    t_pcb* proceso_actual;
    pthread_t hilo_propio;
} t_io;





#endif