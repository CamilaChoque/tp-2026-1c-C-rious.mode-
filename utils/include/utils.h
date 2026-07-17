#ifndef UTILS_H_
#define UTILS_H_

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include <commons/string.h>
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include "protocolo.h"
#include <commons/config.h>
#include <semaphore.h>
#include <stdbool.h>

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

typedef struct
{
	uint32_t pid;
	uint8_t prioridad_actual;
	int8_t prioridad_original_reservada;
	char *path_instrucciones;
	estados_t estado;
	// cuando hace peticion IO
	op_code peticion_externa;
	void *contexto_io;
	bool consumiendo_io;
	// uso de mutex
	//char *uso_mutex; //aplicado asi el mutex sabe que mutex esta esperando este proceso en procesos_lista_espera 
	// contador suspension
	pthread_t h_espera;
	pthread_mutex_t mtx_pcb;

	uint64_t tiempo_ingreso_suspension;
	uint64_t tiempo_total_suspension;

} t_pcb;

extern t_log *logger;

void saludar(char *quien);
int iniciar_servidor(char *puerto);

int esperar_conexion(int socket_servidor);
int crear_conexion(char *ip, char *puerto);
t_paquete *crear_paquete(op_code codigo);
void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio);
void enviar_paquete(t_paquete *paquete, int socket_cliente);
void eliminar_paquete(t_paquete *paquete);
op_code recibir_operacion(int socket_cliente);
void *serializar_paquete(t_paquete *paquete, int bytes);
op_code recibir_operacion(int socket);
uint32_t recibir_uint32(int socket_cliente);
t_paquete *recibir_paquete(int socket_cliente);
t_buffer* obtener_buffer (int socket_cliente);
void terminar_programa(int conexion, t_log *logger, t_config *config);

#endif
