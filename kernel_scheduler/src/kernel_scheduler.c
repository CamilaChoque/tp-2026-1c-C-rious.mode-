#include "../include/kernel_scheduler.h"

t_log* logger;
int socket_servidor;
int socket_kernel_memory;
int socket_cpu;
int socket_memory_stick;
int socket_swap;
int socket_io;

t_config* config;
t_log_level log_level;
int puerto_escucha;
char* ip_kernel_memory;
int puerto_kernel_memory;
int puerto_cpu;


int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    obtener_config();

    logger = log_create("kernel.log","KERNEL",true,log_level);
    socket_servidor = iniciar_servidor(puerto_escucha);

    socket_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);

    socket_cpu = esperar_conexion(socket_servidor);
    log_info(logger,"Se conecto cpu al kernel.")
    socket_memory_stick = esperar_conexion(socket_servidor);
    log_info(logger,"Se conecto memory stick al kernel.")
    socket_swap = esperar_conexion(socket_servidor);
    log_info(logger,"Se conecto swap al kernel.")
    socket_io = esperar_conexion(socket_servidor);
    log_info(logger,"Se conecto io al kernel.")
    
    return 0;
}

void obtener_config(){
    config = config_create("kernel_scheduler.config");
    puerto_escucha = config_get_int_value(config,"PUERTO_ESCUCHA");
    log_level = log_level_from_string(config,"LOG_LEVEL");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_int_value(config,"PUERTO_KERNEL_MEMORY");

	if (config == NULL ){
		perror("No se pudo cargar el config.");
		exit(EXIT_FAILURE);
	}

    return config;
}
