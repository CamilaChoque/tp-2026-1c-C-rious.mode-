#ifndef UTILS_H_
#define UTILS_H_


#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/config.h>
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>
#include<pthread.h>
#include"protocolo.h"
#include<semaphore.h>
#include<commons/collections/queue.h>

typedef struct
{
	uint32_t size;
	uint32_t offset;
	void *stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer *buffer;
} t_paquete;

typedef struct{
	int pid;
	estados_t estado;
	int prioridad;
    uint32_t pc;
    uint8_t  ax, bx, cx, dx;
    uint32_t eax, ebx, ecx, edx;
    uint32_t si, di;	
} t_pcb;


typedef struct {
    int    socket;
    int    id;
    t_pcb* proceso_actual; // Si es NULL es porque esta libre
} t_cpu_info;

extern t_log* logger;

// Prototipos de funciones
void saludar(char* quien);
int iniciar_servidor(char* puerto);
int esperar_conexion(int socket_servidor);
int crear_conexion(char *ip, char* puerto);

// Manejo de Paquetes
t_paquete* crear_paquete(op_code codigo);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void* serializar_paquete(t_paquete* paquete, int bytes);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
void crear_buffer(t_paquete* paquete);

// Recepcion
op_code recibir_operacion(int socket_cliente);
void recibir_mensaje(int socket_cliente);
void* recibir_buffer(int* size, int socket_cliente);


void terminar_programa(int conexion, t_log* logger, t_config* config);


#endif
