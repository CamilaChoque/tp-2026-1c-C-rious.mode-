#ifndef UTILS_H_
#define UTILS_H_


#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<commons/config.h>
#include<string.h>
#include<assert.h>
#include<protocolo.h>


void saludar(char* quien);
int iniciar_servidor(int puerto);
int esperar_conexion(int socket_servidor);
int crear_conexion(char *ip, int puerto);



#endif
