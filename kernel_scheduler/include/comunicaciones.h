#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"
#include "evaluaciones.h"
#include "estructuras.h"
#include "procesos.h"
#include "config_kernel_scheduler.h"
#include "admin_mutex.h"

extern t_list *l_mutex_syscall;
extern sem_t sem_proceso_creado;

/*typedef struct
{
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t tamanio;
} t_cxt_memoria;
typedef struct
{
    uint32_t pid;
    uint32_t direc_fisica;
    uint32_t tamanio;
}t_cxt_std;

typedef struct{
    uint32_t pid;
    uint8_t tiempo;
}t_cxt_sleep;
typedef struct
{
    uint32_t pid;
    char *path_intrucciones;
    uint32_t prioridad;
}t_cxt_init;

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
}t_pedido_km;*/

extern int socket_cpu;
extern int socket_io;
extern uint32_t pid_a_buscar;
extern int socket_a_buscar;

void *atender_cliente(void *arg);
void *atender_cpu(void *arg);
void *atender_io(void *arg);
void *atender_memoria(void *arg);
void aceptar_conexion(int socket_cliente);
void iniciar_detencion_cpu(void (*operacion)(void*));
void finalizar_procesos();

/*t_cxt_std *recv_contexto_std(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_alloc(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_free(int socket_cliente);
t_cxt_sleep *recv_contexto_sleep(int socket_cliente);
t_cxt_init *recv_contexto_init(int socket_cliente);
t_mutex *recv_contexto_mutex(int socket_cliente);
uint32_t recv_pid(int socket_cliente);
char *recv_string(int socket_cliente);

void enviar_KM(op_code operacion, void *arg);
void enviar_IO(op_code operacion, t_pcb* proceso);
void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso);*/
void evaluar_el_siguiente_desuspendido();
void atender_siguiente_en_espera(op_code peticion);

#endif
