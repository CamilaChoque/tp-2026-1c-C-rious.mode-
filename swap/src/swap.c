#include"../include/swap.h"

t_config* config;
t_log* logger;
t_log_level log_level;

char* puerto_swap;
int socket_kernel_memory;
char* ip_kernel_memory;
char* puerto_kernel_memory;


int main(int argc, char* argv[]) {

    saludar("swap");
    obtener_config();
    logger = iniciar_log();
    int socket_kernel_memory = conectar_con_km_handshake(ip_kernel_memory, puerto_kernel_memory, logger, config);
    if (socket_kernel_memory < 0) {
        log_error(logger, "Abortando ejecución del módulo SWAP por fallo de conexión.");
        log_destroy(logger);
        config_destroy(config);
        return EXIT_FAILURE;
    }
    


 //no te olvides de destruir y cerrar log, config y socket
    return EXIT_SUCCESS;
}


void obtener_config(){
    config = config_create("swap.config");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
}

t_log* iniciar_log(void){
    t_log* nuevo_log;
    nuevo_log=log_create("swap.log","SWAP",true,log_level);
    return nuevo_log;
}

/**
 * @brief Analiza si recibio bytes de la comunicacion, -1 si esta mal
 * 
 * @param bytes_recibidos 
 * @param respuesta 
 * @param logger 
 * @return int 
 */
int chequeo_respuesta_recv(ssize_t bytes_recibidos, t_log* logger){
    if (bytes_recibidos <= 0){
        log_error(logger, "El Kernel memory no respondio o se desconecto");
        return -1;
    }
    log_info(logger, "recibi el mensaje");
    return 0;
}

/**
 * @brief hace el hanshake, -1 si da error, 1 si esta bien
 * 
 * @param socket_kernel_memory 
 * @param logger 
 * @return int 
 */
int handshake_con_kernel_memory(int socket_kernel_memory, t_log *logger){ 
    op_code presentacion = SWAP;
    op_code respuesta;
    send(socket_kernel_memory, &presentacion, sizeof(op_code), 0);
    ssize_t bytes_recibidos = recv(socket_kernel_memory, &respuesta, sizeof(op_code), MSG_WAITALL);
    if (chequeo_respuesta_recv(bytes_recibidos, logger)==-1){
        return EXIT_FAILURE;
    }
    switch(respuesta){
        case HANDSHAKE_OK:
        log_info(logger, "¡Handshake exitoso!");
        return EXIT_SUCCESS;
        break;

        case HANDSHAKE_ERROR:
        log_error(logger, "El Kernel memory rechazó el Handshake.");
        return EXIT_FAILURE;
        break;

        default:
        log_error(logger, "Recibí un código inesperado");
        return EXIT_FAILURE;
    }
}

int conectar_con_km_handshake(char* ip_kernel_memory, char* puerto_kernel_memory, t_log* logger, t_config* config){

    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    
    if (socket_kernel_memory ==-1){
        log_error(logger, "No se pudo establecer la conexion con el Kernel Memory. Abortando...");
        terminar_programa(socket_kernel_memory, logger, config);
        return -1;
    }
    log_info(logger, "## Conectado a Kernel Memory");
    if(handshake_con_kernel_memory(socket_kernel_memory, logger)==EXIT_FAILURE){
        terminar_programa(socket_kernel_memory, logger, config);
        return -1;
    }
    return socket_kernel_memory;
}