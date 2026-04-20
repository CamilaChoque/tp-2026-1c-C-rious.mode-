#include "../include/cpu.h"

int socket_kernel_scheduler;
int socket_kernel_memory;
t_list *lista_memory_sticks;
sem_t sem_lista_memory_sticks;
t_config *config;
t_log *logger;
t_log_level log_level;
char *ip_kernel_scheduler;
char *puerto_kernel_scheduler;
char *ip_kernel_memory;
char *puerto_kernel_memory;

int main(int argc, char *argv[])
{
    char* config_path = argv[1];
    if (config_path == NULL) {  
        error_show("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }

    saludar("cpu");
    obtener_config(config_path);

    logger = log_create("cpu.log", "CPU", true, log_level);

    if (logger == NULL)
    {
        perror("No se pudo loggear\n");
        exit(1);
    }

    log_info(logger, "Logger iniciado");

    conectar_kernel_scheduler();
    conectar_kernel_memory();
    lista_memory_sticks = list_create();
    sem_init(&sem_lista_memory_sticks, 0, 1);

    log_info(logger, "CPU lista");
    return 0;
}
