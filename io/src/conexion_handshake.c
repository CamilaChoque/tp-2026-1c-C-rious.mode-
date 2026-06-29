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

    uint32_t tipo_io= (uint32_t) io;
    t_paquete *paquete = crear_paquete(IO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, tipo_io);
    enviar_paquete(paquete,socket_kernel_scheduler);
    eliminar_paquete(paquete);

    // respuesta = recibir_operacion(socket_kernel_scheduler);

    // switch(respuesta){
    //     case HANDSHAKE_OK:
    //     log_info(logger, "¡Handshake exitoso!");
    //     break;

    //     case HANDSHAKE_ERROR:
    //     log_error(logger, "El Kernel scheduler rechazó el Handshake.");
    //     break;

    //     default:
    //     log_error(logger, "Recibí un código inesperado");
    // }
}

int conectar_con_ks_handshake(char* ip_kernel_scheduler, char* puerto_kernel_scheduler){
    
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    
    if (socket_kernel_scheduler ==-1){
        log_error(logger, "No se pudo establecer la conexion con el Kernel Scheduler. Abortando...");
        return -1;
    }
    log_info(logger, "## Conectado a Kernel Scheduler");
    return socket_kernel_scheduler;
}