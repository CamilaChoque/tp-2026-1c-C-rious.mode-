#include"../include/io.h"

/**
 * @brief Analiza si recibio bytes de la comunicacion, -1 si esta mal
 * 
 * @param bytes_recibidos 
 * @param respuesta 
 * @param logger 
 * @return int 
 */
int chequeo_respuesta_recv(ssize_t bytes_recibidos){
    if (bytes_recibidos <= 0){
        log_error(logger, "El Kernel scheduler no respondio o se desconecto");
        return -1;
    }
    log_info(logger, "recibi el mensaje");
    return 0;
}

/**
 * @brief hace el hanshake con el op_code que le das
 * 
 * @param socket_kernel_scheduler 
 * @param logger 
 * @return int 
 */
void handshake_con_kernel_scheduler(int socket_kernel_scheduler, op_code io){
    op_code respuesta;

    ssize_t bytes_enviados = send(socket_kernel_scheduler, &io, sizeof(op_code), 0);
    if (bytes_enviados <= 0) {
        log_error(logger, "Error al enviar el handshake de presentación.");
        return;
    }

    recv(socket_kernel_scheduler, &respuesta, sizeof(op_code), MSG_WAITALL);

    switch(respuesta){
        case HANDSHAKE_OK:
        log_info(logger, "¡Handshake exitoso!");
        break;

        case HANDSHAKE_ERROR:
        log_error(logger, "El Kernel scheduler rechazó el Handshake.");
        break;

        default:
        log_error(logger, "Recibí un código inesperado");
    }
}

int conectar_con_ks_handshake(char* ip_kernel_scheduler, char* puerto_kernel_scheduler){
    
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    
    if (socket_kernel_scheduler ==-1){
        log_error(logger, "No se pudo establecer la conexion con el Kernel Scheduler. Abortando...");
        terminar_programa(socket_kernel_scheduler, logger, config);
        return -1;
    }
    log_info(logger, "## Conectado a Kernel Scheduler");
    return socket_kernel_scheduler;
}