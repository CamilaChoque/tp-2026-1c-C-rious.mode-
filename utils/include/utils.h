#ifndef UTILS_H_
#define UTILS_H_


#include<stdio.h>
#include<stdlib.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/config.h>
#include<commons/collections/list.h>
#include<commons/config.h>
#include<string.h>
#include<assert.h>
#include <pthread.h>
#include "protocolo.h"
#include<commons/config.h>

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

void saludar(char* quien);
int iniciar_servidor(char* puerto,t_log* logger);
int esperar_conexion(int socket_servidor,t_log* logger);
int crear_conexion(char *ip, char* puerto);
void crear_buffer(t_paquete* paquete);
void* serializar_paquete(t_paquete* paquete, int bytes);
void* recibir_buffer(int* size, int socket_cliente);
int recibir_operacion(int socket);


#endif
