#include"../include/io.h"

t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_io;
char* puerto_kernel_scheduler;
char* ip_kernel_scheduler;



int main(int argc, char* argv[]) {
    
    // Verificar que se hayan proporcionado los argumentos necesarios
    if (argc < 3)
    {
        error_show("Uso: nombre_programa <Archivo Config> <Tipo IO>\n");
        return EXIT_FAILURE;
    }

    // Obtener la ruta del archivo de configuración desde los argumentos
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        error_show("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }
    
    //obtengo el tipo de io
    char* tipo_io = argv[2];
    saludar("io");
    obtener_config(config_path);
    logger = iniciar_log();
    
    int socket_kernel_scheduler = conectar_con_km_handshake (ip_kernel_scheduler, puerto_kernel_scheduler, logger, config);
    if (socket_kernel_scheduler < 0) {
        log_error(logger, "Abortando ejecución del módulo IO por fallo de conexion.");
        log_destroy(logger);
        config_destroy(config);
        return EXIT_FAILURE;
    }

    inicio_tipo_de_io (socket_kernel_scheduler, tipo_io);

    close(socket_kernel_scheduler); 
    log_destroy(logger);
    config_destroy(config);
    return EXIT_SUCCESS;
}
