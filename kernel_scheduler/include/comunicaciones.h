#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "evaluaciones.h"
#include "planificacion.h"
typedef enum{
    LIBRE,
    OCUPADO
}disponibilidad;
typedef struct{
    int id;
    disponibilidad estado;
    int socket;
    pthread_t h_quantum;
} t_cpu;

typedef struct {
    int socket_cpu;
    int id_cpu;
    t_pcb* proceso_actual;
    pthread_t h_quantum;
} t_cpu_info;

typedef struct{
    int io_id;
    disponibilidad estado;
    int socket_fd;
} t_io;
//Esto es para hacer una lista con los modulos conectados, implementar mas adelante.

extern int socket_cpu;
extern int socket_io;
extern int pid_a_buscar;
extern int socket_a_buscar;

void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);
void aceptar_conexion(int socket_cliente);
int recibir_pid(int socket_cliente);
void enviar_IO(op_code operacion, int pid);
bool proc_block_contiene(t_list* l_block,op_code IO_STDIN);
void enviar_IO(op_code operacion, t_pcb proceso);
bool socket_cpu_encontrado(void* p);
bool pid_encontrado(void* p);
#endif