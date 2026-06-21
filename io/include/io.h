#ifndef IO_H
#define IO_H

#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include <commons/error.h>

extern t_config* config;
extern t_log* logger;
extern t_log_level log_level;
extern char* puerto_io;
extern char* puerto_kernel_scheduler;
extern char* ip_kernel_scheduler;

//de configuraciones.c
void obtener_config(char *ruta_config);
t_log* iniciar_log(void);

//de conexion_handshake
int chequeo_respuesta_recv(ssize_t bytes_recibidos);
void handshake_con_kernel_scheduler(int socket_kernel_scheduler, op_code tipo_io);
int conectar_con_ks_handshake(char* ip_kernel_scheduler, char* puerto_kernel_scheduler);

//de atender_tipo_io
void inicio_tipo_de_io(int socket_kernel_scheduler, char* tipo_io);
void atencion_io_stdin(int socket_kernel_scheduler);
void atencion_io_stdout(int socket_kernel_scheduler);
void atencion_io_sleep(int socket_kernel_scheduler);

//generales de atender_tipo_io
t_paquete* obtener_y_chequear_paquete_y_opcode(int socket_kernel_scheduler, op_code op);
void enviar_pid_io(int socket_kernel_scheduler, uint32_t pid, op_code codigo_operacion);
void enviar_pid_y_sting_io(int socket_kernel_scheduler, uint32_t pid, uint32_t cantidad_caracteres, char* mensaje);
char* leer_stdin_io (uint32_t cantidad_caracteres);

#endif
