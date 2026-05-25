#include "../include/utils.h"
#include "../include/serializacion.h"

void saludar(char *quien)
{
	printf("Hola desde %s!!\n", quien);
}

extern t_log *logger;

int iniciar_servidor(char *puerto)
{

	int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	int err = getaddrinfo(NULL, puerto, &hints, &servinfo);

	if (err != 0)
	{
		// Si no reconoce 'logger', usá fprintf para ver el error
		fprintf(stderr, "Error en getaddrinfo: %s\n", gai_strerror(err));
		return -1;
	}

	// Creamos el socket de escucha del servidor
	socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);

	// Esto lo agregue porque esta en la guia, pero no ejecute el servidor con esto, fijarse si funciona.
	if (setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) == -1)
	{
		log_error(logger, "Error en setsockopt");
		exit(1);
	}

	// Asociamos el socket a un puerto
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_trace(logger, "Listo para escuchar a mi cliente");

	return socket_servidor;
}

int esperar_conexion(int socket_servidor)
{

	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);

	if (socket_cliente != -1)
	{
		log_info(logger, "Se conecto un cliente!");
	}
	else
	{
		log_info(logger, "Error al aceptar al cliente.");
	}

	return socket_cliente;
}

int crear_conexion(char *ip, char *puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	int err = getaddrinfo(ip, puerto, &hints, &server_info); // Esto es para verificar que no me devuelva un 0 que pueda romper.

	if (err != 0)
	{
		// gai_strerror convierte el código de error en un mensaje que podés leer
		fprintf(stderr, "Error en getaddrinfo: %s\n", gai_strerror(err));
		return -1;
	}

	int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

	if (socket_cliente == -1)
	{
		freeaddrinfo(server_info);
		return -1;
	}

	if (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1)
	{
		printf("Error al conectar al servidor.\n");
		freeaddrinfo(server_info);
		close(socket_cliente);
		return -1;
	}

	freeaddrinfo(server_info);

	return socket_cliente;
}

t_paquete *crear_paquete(op_code codigo)
{
	t_paquete *paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = codigo;
	// crear_buffer(paquete);
	// recibir_buffer
	return paquete;
}

void agregar_a_paquete(t_paquete *paquete, void *valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
	// iria agregar_buffer
}

void enviar_paquete(t_paquete *paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2 * sizeof(int);
	void *a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void eliminar_paquete(t_paquete *paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

op_code recibir_operacion(int socket_cliente)
{
	op_code cod_op;
	if (recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return HANDSHAKE_ERROR;
	}
}

void *serializar_paquete(t_paquete *paquete, int bytes)
{
	void *magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento += sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento += paquete->buffer->size;

	return magic;
}

void *recibir_buffer(uint32_t *size, int socket_cliente)
{
	// aca hay un problema, si lo usamos en otro contexto que no sea el de llenar paquete,
	// va a hacer un segmentation fault porque no le hace malloc al buffer
	void *buffer;
	recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
	buffer = malloc(*size);
	recv(socket_cliente, buffer, *size, MSG_WAITALL);
	return buffer;
}

/**
 * @brief obtiene un int32 de un recv, da 0 si falla
 *
 * @param socket_cliente
 * @return uint32_t
 */
uint32_t recibir_uint32(int socket_cliente)
{
	uint32_t int_a_recibir;
	if (recv(socket_cliente, &int_a_recibir, sizeof(uint32_t), MSG_WAITALL) == sizeof(uint32_t))
	{
		return int_a_recibir;
	}
	else
	{
		close(socket_cliente);
		return 0;
	}
}

/**
 * @brief arma un paquete y obtiene sus campos
 *
 * @param socket_cliente del que se recibe el mensaje
 * @return t_paquete* completo con op_code y buffer
 */
t_paquete *recibir_paquete(int socket_cliente)
{
	op_code operacion = recibir_operacion(socket_cliente);

	t_paquete paquete_a_deserializar = crear_paquete(operacion);

	uint32_t size_payload = recibir_uint32(socket_cliente);
	if (size_payload > 0)
	{
		// crea y llena el buffer
		paquete_a_deserializar->buffer = crear_buffer(size_payload);
		recv(socket_cliente, paquete_a_deserializar->buffer, size_payload, MSG_WAITALL);
	}
	else
	{
		paquete_a_deserializar->buffer = NULL;
	}
	return paquete_a_deserializar;
}

void agregar_buffer_a_pauqete(t_paquete *paquete, t_buffer *buffer)
{
	if (paquete == NULL || buffer == NULL)
	{
		log_error(logger, "Error: Paquete o Buffer apuntan a NULL");
		return;
	}

	// Si ya existía un buffer residual en el paquete, lo liberamos para evitar Memory Leaks
	if (paquete->buffer != NULL)
	{
		liberar_buffer(paquete->buffer);
	}

	// Asignamos el buffer al paquete
	paquete->buffer = buffer;
}

void terminar_programa(int conexion, t_log *logger, t_config *config)
{
	if (logger != NULL)
	{
		log_destroy(logger);
	}

	if (config != NULL)
	{
		config_destroy(config);
	}

	close(conexion);
}