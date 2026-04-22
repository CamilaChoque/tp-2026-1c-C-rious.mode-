#ifndef UTILS_H_
#define UTILS_H_

<<<<<<< HEAD

#include<stdio.h>
#include<stdlib.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/config.h>
#include<commons/collections/list.h>
#include <commons/collections/queue.h>
#include<string.h>
#include<assert.h>
=======
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <string.h>
#include <assert.h>
>>>>>>> develop
#include <pthread.h>
#include "protocolo.h"
#include <commons/config.h>
#include <semaphore.h>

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

extern t_log *logger;

<<<<<<< HEAD
}pcb_t;

extern t_log* logger;


void saludar(char* quien);
int iniciar_servidor(char* puerto);
=======
void saludar(char *quien);
int iniciar_servidor(char *puerto);
>>>>>>> develop
int esperar_conexion(int socket_servidor);
int crear_conexion(char *ip, char *puerto);
t_paquete *crear_paquete(op_code codigo);
void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio);
void enviar_paquete(t_paquete *paquete, int socket_cliente);
void eliminar_paquete(t_paquete *paquete);
op_code recibir_operacion(int socket_cliente);
void recibir_mensaje(int socket_cliente);
// void crear_buffer(t_paquete *paquete);
void *serializar_paquete(t_paquete *paquete, int bytes);
void *recibir_buffer(int *size, int socket_cliente);
op_code recibir_operacion(int socket);
void terminar_programa(int conexion, t_log *logger, t_config *config);

#endif
