#include <../include/config_kernel_scheduler.h>

t_config *config;
t_log * logger;
t_log_level log_level;

char* puerto;
char* ip_kernel_memory;
char* puerto_kernel_memory;


t_config* obtener_config(){
    config = config_create("kernel_scheduler.config");

    if (config == NULL ){
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    puerto = config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

    printf("Config cargado correctamente.\n");

    return config;
}

t_log* iniciar_logger(void){
    t_log* nuevo_log;

    nuevo_log = log_create("./kernel.log","KERNEL",true,log_level);

    if(nuevo_log == NULL){
        printf("ERROR creando logger.\n");
        exit(EXIT_FAILURE);
    }

    printf("Logger conectado correctamente.\n");

    return nuevo_log;
}
