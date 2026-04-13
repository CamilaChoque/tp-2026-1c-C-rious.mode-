#include "../include/utils.h"

void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}
t_log* logger_util;

int iniciar_servidor(char* puerto) {

	int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;


	int err = getaddrinfo(NULL, puerto, &hints, &servinfo);

    if(err != 0) {
        // Si no reconoce 'logger', usá fprintf para ver el error
        fprintf(stderr, "Error en getaddrinfo: %s\n", gai_strerror(err));
        return -1;
    }


	// Creamos el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family,servinfo->ai_socktype,servinfo->ai_protocol);


	//Esto lo agregue porque esta en la guia, pero no ejecute el servidor con esto, fijarse si funciona.
	if (setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) == -1) { log_error(logger_util, "Error en setsockopt"); exit(1);}

	// Asociamos el socket a un puerto
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_trace(logger_util, "Listo para escuchar a mi cliente");

	return socket_servidor;
}


int esperar_conexion(int socket_servidor) {

	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);

	if (socket_cliente != -1){
	log_info(logger_util, "Se conecto un cliente!");	
	} else{
		log_info(logger_util, "Error al aceptar al cliente.");
	}



	return socket_cliente;
}

int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	int err = getaddrinfo(ip, puerto, &hints, &server_info); //Esto es para verificar que no me devuelva un 0 que pueda romper.

	if (err != 0) {
        // gai_strerror convierte el código de error en un mensaje que podés leer
        fprintf(stderr, "Error en getaddrinfo: %s\n", gai_strerror(err));
        return -1;
    }

	int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype,server_info->ai_protocol);

	if (socket_cliente == -1) {
        freeaddrinfo(server_info);
        return -1;
    }

	if(connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1){
		printf("Error al conectar al servidor.\n");
		freeaddrinfo(server_info);
        close(socket_cliente);
		return -1;
	}

	freeaddrinfo(server_info);

	return socket_cliente;
}