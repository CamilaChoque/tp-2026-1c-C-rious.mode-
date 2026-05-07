#include"../include/io.h"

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
        log_error(logger, "El Kernel scheduler no respondio o se desconecto");
        return -1;
    }
    log_info(logger, "recibi el mensaje");
    return 0;
}

/**
 * @brief hace el hanshake, -1 si da error, 1 si esta bien
 * 
 * @param socket_kernel_scheduler 
 * @param logger 
 * @return int 
 */
int handshake_con_kernel_scheduler(int socket_kernel_scheduler, t_log *logger){
    op_code presentacion = IO;
    op_code respuesta;

    ssize_t bytes_enviados = send(socket_kernel_scheduler, &presentacion, sizeof(op_code), 0);
    if (bytes_enviados <= 0) {
        log_error(logger, "Error al enviar el handshake de presentación.");
        return -1;
    }

    ssize_t bytes_recibidos = recv(socket_kernel_scheduler, &respuesta, sizeof(op_code), MSG_WAITALL);
    if (chequeo_respuesta_recv(bytes_recibidos, logger)==-1){
        return -1;
    }

    switch(respuesta){
        case HANDSHAKE_OK:
        log_info(logger, "¡Handshake exitoso!");
        return 0;
        break;

        case HANDSHAKE_ERROR:
        log_error(logger, "El Kernel scheduler rechazó el Handshake.");
        return -1;
        break;

        default:
        log_error(logger, "Recibí un código inesperado");
        return -1;
    }
}

int conectar_con_km_handshake(char* ip_kernel_scheduler, char* puerto_kernel_scheduler, t_log* logger, t_config* config){
    
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    
    if (socket_kernel_scheduler ==-1){
        log_error(logger, "No se pudo establecer la conexion con el Kernel Scheduler. Abortando...");
        terminar_programa(socket_kernel_scheduler, logger, config);
        return -1;
    }
    log_info(logger, "## Conectado a Kernel Scheduler");

    if(handshake_con_kernel_scheduler(socket_kernel_scheduler, logger)==-1){
        terminar_programa(socket_kernel_scheduler, logger, config);
        return -1;
    }
    return socket_kernel_scheduler;
}