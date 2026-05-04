#include"../include/io.h"

void atencion_io_stdin(int socket_kernel_scheduler){
    while (1)
    {
        t_paquete* paquete = llenar_paquete_para_deserializar(socket_kernel_scheduler);
        if (paquete == NULL)
        {
            log_error(logger, "Kernel scheduler desconectado");
            close(socket_kernel_scheduler);
            break;
        }
        else if (paquete->codigo_operacion != IO_STDIN)
        {
            log_error(logger, "el codigo de operacion no es el correcto. Abortando...");
            close(socket_kernel_scheduler);
            eliminar_paquete(paquete);
            break;
        }
        //deserializo
        uint32_t pid = leer_uint32_de_buffer(paquete->buffer);
        uint32_t cantidad_caracteres = leer_uint32_de_buffer(paquete->buffer);
        log_info(logger, "## PID: %d - Inicio de IO", pid);
        log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, cantidad_caracteres);

    //esta mal desarrollada esta logica, hace un doble malloc, completar
        char* buffer_temp [cantidad_caracteres+1];
        if (fgets(buffer_temporal, sizeof(buffer_temporal), stdin) != NULL) {
        size_t leido = strlen(buffer_temp);
        if (leido > 0 && buffer_temp[leido - 1] == '\n') {
            buffer_temp[leido - 1] = '\0';
            leido--; 
        }
        void* buffer_a_enviar = malloc(cantidad_caracteres);   
        memset(buffer_a_enviar, 0, cantidad_caracteres);
        memcpy(buffer_a_enviar, buffer_temp, (leido > tam_solicitado) ? tam_solicitado : leido);
        }

        log_info(logger, "## PID: %d - Fin de IO", pid);

        t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(buffer_envio, pid);
        agregar_string_a_buffer(buffer_envio, cantidad_caracteres, buffer_a_enviar);
        t_paquete* paquete_envio = crear_paquete(FIN_IO);
        paquete->buffer = buffer_envio;
        enviar_paquete(paquete_envio, socket_kernel_scheduler);
 
        eliminar_paquete(paquete_envio);
        eliminar_paquete(paquete);
    }
}
void atencion_io_stdout(int socket_kernel_scheduler){
    while (1)
    {
        t_paquete* paquete = llenar_paquete_para_deserializar(socket_kernel_scheduler);
        if (paquete == NULL)
        {
            log_error(logger, "Kernel scheduler desconectado");
            close(socket_kernel_scheduler);
            break;
        }
        else if (paquete->codigo_operacion != IO_STDOUT)
        {
            log_error(logger, "el codigo de operacion no es el correcto. Abortando...");
            close(socket_kernel_scheduler);
            eliminar_paquete(paquete);
            break;
        }
        //deserializo
        uint32_t pid = leer_uint32_de_buffer(paquete->buffer);
        uint32_t longitud_string;
        char* string_a_escribir = leer_string_de_buffer(paquete->buffer, &longitud_string);
        log_info(logger, "## PID: %d - Inicio de IO", pid);
        log_info(logger, "## PID: %d - %s", pid, string_a_escribir);

      //printf("%s", string_a_escribir);
        log_info(logger, "%s", string_a_escribir);

        log_info(logger, "## PID: %d - Fin de IO", pid);

        //mandarle un paquete con opcode y pid
        t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(buffer_envio, pid);
        t_paquete* paquete_envio = crear_paquete(FIN_IO);
        paquete->buffer = buffer_envio;
        enviar_paquete(paquete_envio, socket_kernel_scheduler);
 
        eliminar_paquete(paquete_envio);
        eliminar_paquete(paquete);
    }
}

void atencion_io_sleep(int socket_kernel_scheduler){
    while (1)
    {
        t_paquete* paquete = llenar_paquete_para_deserializar(socket_kernel_scheduler);
        if (paquete == NULL)
        {
            log_error(logger, "Kernel scheduler desconectado");
            close(socket_kernel_scheduler);
            break;
        }
        else if (paquete->codigo_operacion != IO_SLEEP)
        {
            log_error(logger, "el codigo de operacion no es el correcto. Abortando...");
            close(socket_kernel_scheduler);
            eliminar_paquete(paquete);
            break;
        }
        //deserializo
        uint32_t pid = leer_uint32_de_buffer(paquete->buffer);
        uint32_t tiempo_sleep = leer_uint32_de_buffer(paquete->buffer);
        log_info(logger, "## PID: %d - Inicio de IO", pid);
        log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_sleep);
        
        usleep(tiempo_sleep * 1000);

        log_info(logger, "## PID: %d - Fin de IO", pid);

        //mandarle un paquete con opcode y pid
        t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(buffer_envio, pid);
        t_paquete* paquete_envio = crear_paquete(FIN_IO);
        paquete->buffer = buffer_envio;
        enviar_paquete(paquete_envio, socket_kernel_scheduler);
 
        eliminar_paquete(paquete_envio);
        eliminar_paquete(paquete);
    }
}
