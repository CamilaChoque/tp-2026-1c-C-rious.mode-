#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "evaluaciones.h"
#include "estructuras.h"
#include "procesos.h"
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
    int pid;
}t_ped_std;
typedef struct{
    int tiempo;
    int pid;
}t_ped_sleep;

typedef struct{
    char* path_intrucciones;
    int prioridad;
    int pid;
}t_ped_init;

extern int socket_cpu;
extern int socket_io;
extern int pid_a_buscar;
extern int socket_a_buscar;

void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);
void aceptar_conexion(int socket_cliente);

t_ped_std* recibir_ped_std(int socket_cliente);
t_ped_memoria* recibir_ped_memoria(int socket_cliente);
t_ped_sleep* recibir_ped_sleep(int socket_cliente);
t_ped_init* recibir_ped_init(int socket_cliente);
int recibir_pid(int socket_cliente);


void enviar_IO(op_code operacion, void* pedido);
void cargar_paquete_std(t_paquete* paquete, void* arg);
void cargar_paquete_sleep(t_paquete* paquete, void* arg);
void enviar_KM(op_code operacion, t_ped_memoria* pedido,int socket_fd);
void enviar_interrupcion(t_cpu_aux cpu_trabajando);
void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);

#endif
