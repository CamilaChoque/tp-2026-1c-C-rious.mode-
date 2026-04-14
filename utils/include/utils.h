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


typedef struct {
    int thread_id;
    int iterations;
    char* message;
} thread_args_t;

void saludar(char* quien);
int iniciar_servidor(char* puerto,t_log* logger);
int esperar_conexion(int socket_servidor,t_log* logger);
int crear_conexion(char *ip, char* puerto);


#endif
