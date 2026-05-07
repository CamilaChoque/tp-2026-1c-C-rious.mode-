#include"../include/io.h"

t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_io;
char* puerto_kernel_scheduler;
char* ip_kernel_scheduler;



int main(int argc, char* argv[]) {
    /*
    // Verificar que se hayan proporcionado los argumentos necesarios
    if (argc < 3)
    {
        error_show("Uso: %s <Archivo Config> <Tipo IO>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Obtener la ruta del archivo de configuración desde los argumentos
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        error_show("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }
    */
    char* tipo_io = argv[2];
    saludar("io");
    obtener_config();
    logger = iniciar_log();
    
    int socket_kernel_scheduler = conectar_con_km_handshake (ip_kernel_scheduler, puerto_kernel_scheduler, logger, config);
    if (socket_kernel_scheduler < 0) {
        log_error(logger, "Abortando ejecución del módulo IO por fallo de conexion.");
        log_destroy(logger);
        config_destroy(config);
        return EXIT_FAILURE;
    }
    inicio_tipo_de_io (socket_kernel_scheduler, tipo_io);

    close(socket_kernel_scheduler); // Liberamos el File Descriptor en el Kernel
    log_destroy(logger);
    config_destroy(config);
    return EXIT_SUCCESS;
}



void obtener_config(){
    config = config_create("io.config");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
}

t_log* iniciar_log(void){
    t_log* nuevo_log;
    nuevo_log=log_create("io.log","IO",true,log_level);
    return nuevo_log;
}

void inicio_tipo_de_io(int socket_kernel_scheduler, char* tipo_io){
    if(strcmp(tipo_io, "STDIN") == 0){
        log_info(logger, "Se conecto la io de STDIN");
        atencion_io_stdin(socket_kernel_scheduler);
    }
    else if(strcmp(tipo_io, "STDOUT") == 0){
        log_info(logger, "Se conecto la io de STDOUT");
        atencion_io_stdout(socket_kernel_scheduler);
    }
    else if(strcmp(tipo_io, "SLEEP") == 0){
        log_info(logger, "Se conecto la io de SLEEP");
        atencion_io_sleep(socket_kernel_scheduler);
    }
    else{
    log_error(logger, "Tipo de IO '%s' no reconocido. Abortando...", tipo_io);
    close(socket_kernel_scheduler);
    }
}