#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "evaluaciones.h"
#include "estructuras.h"
#include "config_kernel_scheduler.h"
//Esto es para hacer una lista con los modulos conectados, implementar mas adelante.

typedef struct{
    int id_segmento;
    int tamanio;
    int pid;
}t_ped_memoria;
typedef struct{
    uint32_t direc_logica;
    int tamanio;
}t_ped_std;

extern int socket_cpu;
extern int socket_io;
extern int pid_a_buscar;
extern int socket_a_buscar;

void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);
void aceptar_conexion(int socket_cliente);
int recibir_pid(int socket_cliente);
t_ped_std* recibir_ped_std(int socket_cliente);
t_ped_memoria* recibir_ped_memoria(int socket_cliente);
int recibir_ped_sleep(int socket_cliente);

bool proc_block_contiene(t_list* l_block,op_code IO_STDIN);
void enviar_IO(op_code operacion, t_pcb* proceso,void* pedido);

void enviar_KM(op_code operacion, t_ped_memoria* pedido,int socket_fd);
bool socket_cpu_encontrado(void* p);
bool pid_encontrado(void* p);
#endif
