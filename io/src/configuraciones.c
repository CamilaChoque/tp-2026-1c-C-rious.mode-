#include "../include/io.h"

void obtener_config(char *ruta_config){
    //config = config_create("io.config");

    config = config_create(ruta_config);
    if (config == NULL){
        error_show("No se pudo leer el archivo de configuración\n");
        exit(1);
    }

    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
}

t_log* iniciar_log(void){
    t_log* nuevo_log;
    nuevo_log=log_create("io.log","IO",true,log_level);
    if(nuevo_log == NULL){
        error_show("No se pudo loggear\n");
        exit(1);
    }
    return nuevo_log;
}