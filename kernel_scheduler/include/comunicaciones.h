#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../include/estructuras.h"
#include "../include/config_kernel_scheduler.h"
#include "../include/comunicaciones.h"

//sector donde estos metodos son usado por mas de un handler

typedef struct
{
    u_int32_t pid;
    char* bytes;
}t_pedido_io_stdout;

typedef struct
{
    u_int32_t pid;
    uint32_t direc_fisica;
    char* caracteres_leidos;
}t_pedido_km;
typedef struct
{
    uint32_t pid;
    uint32_t direc_fisica;
    uint32_t tamanio;
}t_cxt_std;

typedef struct{
    uint32_t pid;
    uint32_t tiempo;
}t_cxt_sleep;

typedef struct
{
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t tamanio;
} t_cxt_memoria;
typedef struct
{
    uint32_t pid_solicitante;
    char *path_intrucciones;
    uint32_t prioridad_nuevo_proc;
}t_cxt_init;

void liberar_cpu(t_cpu *cpu_actual); //libera la CPU y devuelve el proceso que tenía vinculado
void enviar_IO(op_code operacion, t_pcb* proceso);
void enviar_KM(op_code operacion, void *arg);

void enviar_pid(t_cpu *cpu_disponible, uint32_t pid); //tiene mtx particular cpu integrado
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion); //no integrar mtx
uint32_t recv_pid(int socket_cliente);
char *recv_string(int socket_cliente);
void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
uint64_t obtener_time_actual_ms();
void enviar_a_memoria_protegido(t_paquete* paquete);
void designar_como_desalojada(t_cpu *cpu_actual);
#endif
