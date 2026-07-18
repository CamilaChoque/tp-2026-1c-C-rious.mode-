#include"../include/io.h"

void inicio_tipo_de_io(int socket_kernel_scheduler, char* tipo_io){
    string_to_upper(tipo_io);
    if(strcmp(tipo_io, "STDIN") == 0){
        op_code stdin = IO_STDIN;
        handshake_con_kernel_scheduler(socket_kernel_scheduler, stdin);
        log_debug(logger, "Se conecto la IO STDIN");
        atencion_io_stdin(socket_kernel_scheduler);
    }
    else if(strcmp(tipo_io, "STDOUT") == 0){
        op_code stdout = IO_STDOUT;
        handshake_con_kernel_scheduler(socket_kernel_scheduler, stdout);
        log_debug(logger, "Se conecto la IO STDOUT");
        atencion_io_stdout(socket_kernel_scheduler);
    }
    else if(strcmp(tipo_io, "SLEEP") == 0){
        op_code sleep = IO_SLEEP;
        handshake_con_kernel_scheduler(socket_kernel_scheduler, sleep);
        log_debug(logger, "Se conecto la IO SLEEP");
        atencion_io_sleep(socket_kernel_scheduler);
    }
    else{
    log_error(logger, "Tipo de IO %s no reconocido.", tipo_io);
    close(socket_kernel_scheduler);
    }
}

void atencion_io_stdin(int socket_kernel_scheduler){
    while (1)
    {
        t_buffer* buffer = obtener_buffer_y_chequear_opcode(socket_kernel_scheduler, IO_STDIN);
        if (buffer != NULL){

        uint32_t pid = leer_uint32_de_buffer(buffer);
        uint32_t cantidad_caracteres = leer_uint32_de_buffer(buffer);
        
            log_info(logger, "## PID: %d - Inicio de IO", pid);
            log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, cantidad_caracteres);
        char* mensaje = leer_stdin_io(cantidad_caracteres);
            log_info(logger, "## PID: %d - Fin de IO", pid);
        enviar_pid_y_sting_io(socket_kernel_scheduler, pid, cantidad_caracteres, mensaje);
        
        free(mensaje);
        liberar_buffer(buffer);
        }
    }
}

void atencion_io_stdout(int socket_kernel_scheduler){
    while (1)
    {
        t_buffer* buffer = obtener_buffer_y_chequear_opcode(socket_kernel_scheduler, IO_STDOUT);
        if (buffer != NULL){

        uint32_t pid = leer_uint32_de_buffer(buffer);
        uint32_t longitud_string;
        char* string_a_escribir = leer_string_de_buffer(buffer, &longitud_string);
        
            log_info(logger, "## PID: %d - Inicio de IO", pid);
            log_info(logger, "## PID: %d - %s", pid, string_a_escribir);
            log_info(logger, "## PID: %d - Fin de IO", pid);
        op_code codigo_operacion = FIN_IO_STDOUT;
        enviar_pid_io(socket_kernel_scheduler, pid, codigo_operacion);
        log_debug(logger, "Envie el paquete de STDOUT al KS");

        free(string_a_escribir);
        liberar_buffer(buffer);
        }
    }
}

void atencion_io_sleep(int socket_kernel_scheduler){
    while (1)
    {
        op_code operacion = IO_SLEEP;
        t_buffer* buffer = obtener_buffer_y_chequear_opcode(socket_kernel_scheduler, operacion);
        if (buffer != NULL)
        {
            uint32_t pid = leer_uint32_de_buffer(buffer);
            uint32_t tiempo_sleep = leer_uint32_de_buffer(buffer);
            
            log_info(logger, "## PID: %d - Inicio de IO", pid);
            log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_sleep);  
            usleep(tiempo_sleep * 1000);
            log_info(logger, "## PID: %d - Fin de IO", pid);
            op_code codigo_operacion = FIN_IO_SLEEP;
            enviar_pid_io(socket_kernel_scheduler, pid, codigo_operacion);
            log_debug(logger, "Envie el paquete de SLEEP al KS");
            
            liberar_buffer(buffer);
        }
    }
}

/**
 * @brief obtiene el paquete y se fija que no sea null y que cumpla el op_code requerido
 * 
 * @param socket_kernel_scheduler donde se recibe el paquete
 * @param op tipo de opcode a comparar
 * @return t_paquete* null si no pasa alguno de los chequeos
 */
t_buffer* obtener_buffer_y_chequear_opcode(int socket_kernel_scheduler, op_code op){
    op_code codigo_operacion = recibir_operacion(socket_kernel_scheduler);
    if (codigo_operacion == HANDSHAKE_ERROR || codigo_operacion==-1) {
        log_error(logger, "Kernel scheduler desconectado");
        close(socket_kernel_scheduler);
        exit(1);
        }
    log_debug(logger,"Op. Recibida: %d", codigo_operacion);

    t_buffer *buffer = obtener_buffer(socket_kernel_scheduler);
    if (buffer == NULL)
    {
        log_error(logger, "Kernel scheduler desconectado");
        close(socket_kernel_scheduler);
        exit(1);
    }

    switch (codigo_operacion)
    {
        case HANDSHAKE_OK:
        {
            liberar_buffer(buffer);
            log_debug(logger,"Handshake Exitoso");
            return NULL;
        }

        case IO_SLEEP:
        {
            if (codigo_operacion != op)
            {
                log_error(logger, "el codigo de operacion no es el correcto");
                liberar_buffer(buffer);
                return NULL;
            }
            return buffer;
        }

        case IO_STDIN:
        {
            if (codigo_operacion != op)
            {
                log_error(logger, "el codigo de operacion no es el correcto");
                liberar_buffer(buffer);
                return NULL;
            }
            return buffer;
        }

        case IO_STDOUT:
        {
            if (codigo_operacion != op)
            {
                log_error(logger, "el codigo de operacion no es el correcto");
                liberar_buffer(buffer);
                return NULL;
            }
            return buffer;
        }
        
        default:
        {
            liberar_buffer(buffer);
            log_error(logger,"Operacion desconocida %d", codigo_operacion);
            return NULL;
        }
    }
    
}

/**
 * @brief manda un paquete de FIN_IO con el pid
 * 
 * @param socket_kernel_scheduler socket a donde lo manda
 * @param pid pid del proceso sobre el que se realizo la io
 */
void enviar_pid_io(int socket_kernel_scheduler, uint32_t pid, op_code codigo_operacion){

        t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(buffer_envio, pid);
        t_paquete* paquete_envio = crear_paquete(codigo_operacion);
        paquete_envio->buffer = buffer_envio;
        enviar_paquete(paquete_envio, socket_kernel_scheduler);
 
        eliminar_paquete(paquete_envio);
        
}

/**
 * @brief manda un paquete de FIN_IO con el pid y el string
 * 
 * @param socket_kernel_scheduler socket a donde lo manda
 * @param pid pid del proceso sobre el que se realizo la io
 * @param cantidad_caracteres limite de bytes leidos
 * @param mensaje string leido
 */
void enviar_pid_y_sting_io(int socket_kernel_scheduler, uint32_t pid, uint32_t cantidad_caracteres, char* mensaje){
       
        t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t)*2 + cantidad_caracteres);
        agregar_uint32_a_buffer(buffer_envio, pid);
        agregar_string_a_buffer(buffer_envio, cantidad_caracteres, mensaje);
        op_code codigo = FIN_IO_STDIN;
        t_paquete* paquete_envio = crear_paquete(codigo);
        paquete_envio->buffer = buffer_envio;
        enviar_paquete(paquete_envio, socket_kernel_scheduler);
 
        eliminar_paquete(paquete_envio);
        log_debug(logger, "Envie el paquete de STDIN al KS");
}

/**
 * @brief lee el teclado hasta cantidad de caracteres, o /n y rellena con /0
 * 
 * @param cantidad_caracteres limite de bytes a leer
 * @return char* string leido
 */
char* leer_stdin_io (uint32_t cantidad_caracteres){
    //calloc lo inicializa con /0
    char* buffer = calloc(cantidad_caracteres + 1, sizeof(char));
        if (buffer == NULL) {
            log_error(logger, "Falló la asignación de memoria con calloc");
            return NULL; 
        }
    //aca hace la lectura hasta /n, alcanzar la cantidad o el end of file ()
    if (fgets(buffer, cantidad_caracteres + 1, stdin) != NULL) {
        //string character busca en el string hasta encontrar el caracter
        char* posicion_del_barra_n = strchr(buffer, '\n');
        //si lee un /n, le escribe /0 por encima y completa con /0 hasta cantidad_caracteres
        if (posicion_del_barra_n != NULL) {
            *posicion_del_barra_n = '\0';
            //casteo para que no tire warnings (devolveria ptrdiff_t)
            uint32_t leidos = (uint32_t) (posicion_del_barra_n - buffer);
            memset(buffer + leidos, '\0', cantidad_caracteres - leidos);    
        } 
        //limpio el buffer del stdin para que si escriben de mas, la proxima lectura sea correcta
        else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            }
    }
    else {
        log_error(logger, "Fallo o interrupción al leer de stdin con fgets");
        free(buffer);
        return NULL;
    }
    log_debug(logger, "Lei %s de la terminal", buffer);
    return buffer;
}