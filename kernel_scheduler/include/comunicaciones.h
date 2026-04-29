#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
//#include "config_kernel_scheduler.h"
#include "planificacion.h"
#include "procesos.h"
#include "evaluaciones.h"

typedef enum{
    LIBRE,
    OCUPADO
}disponibilidad;
typedef struct{
    int id; //cpu_id
    disponibilidad estado;
    int socket;  //socket_fd
} t_cpu;

typedef struct{
    int io_id;
    disponibilidad estado;
    int socket_fd;
} t_io;

typedef struct{
    int id_segmento;
    int tamanio;
    int pid;
}t_ped_memoria;
//Esto es para hacer una lista con los modulos conectados, implementar mas adelante.

extern int socket_cpu;
extern int socket_io;

void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);
void aceptar_conexion(int socket_cliente);
int recibir_pid(int socket_cliente);
void enviar_IO(op_code operacion, int pid);
bool proc_block_contiene(t_list* l_block,op_code IO_STDIN);
void enviar_IO(op_code operacion, t_pcb proceso);
t_ped_memoria recibir_ped_memoria(int socket_cliente);
void enviar_KM(op_code operacion, t_ped_memoria pedido,int socket_fd);
#endif