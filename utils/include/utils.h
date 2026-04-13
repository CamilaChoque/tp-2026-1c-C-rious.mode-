#ifndef UTILS_H_
#define UTILS_H_


#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/config.h>
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>


void saludar(char* quien);
int iniciar_servidor(char* puerto);
int esperar_conexion(int socket_servidor);
int crear_conexion(char *ip, int puerto);



#endif
