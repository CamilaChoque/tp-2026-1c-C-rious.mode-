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
        perror("Uso: nombre_programa <Archivo Config> <Tipo IO>\n");
        return EXIT_FAILURE;
    }

    // Obtener la ruta del archivo de configuración desde los argumentos
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        perror("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }
    
    //obtengo el tipo de io
    char* tipo_io_crudo = argv[2];
    char* tipo_io = string_duplicate(tipo_io_crudo);
    string_to_upper(tipo_io);

    saludar("io");
    obtener_config(config_path);
    logger = iniciar_log();
    
    int socket_kernel_scheduler = conectar_con_ks_handshake (ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler < 0) {
        log_error(logger, "Abortando ejecución del módulo IO por fallo de conexion.");
        free(tipo_io);
        log_destroy(logger);
        config_destroy(config);
        return EXIT_FAILURE;
    }

    inicio_tipo_de_io (socket_kernel_scheduler, tipo_io);
    free(tipo_io);

    close(socket_kernel_scheduler); 
    log_destroy(logger);
    config_destroy(config);
    return EXIT_SUCCESS;
}
