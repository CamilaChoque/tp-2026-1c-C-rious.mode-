#include "../include/handlers.h"

void atender_kernel_scheduler(int socket_kernel_scheduler)
{
    while (1)
    {

        op_code codigo_operacion = recibir_operacion(socket_kernel_scheduler);
        switch (codigo_operacion)
        {
            case CREAR_PROCESO:
            {
	            t_buffer * buffer_obtener_path = obtener_buffer(socket_kernel_scheduler);
                obtener_path_handler (socket_kernel_scheduler, buffer_obtener_path);
                liberar_buffer(buffer_obtener_path);
                break;
            }
            case FINALIZAR_PROCESO:
            {
	            t_buffer * buffer_finalizar_proceso = obtener_buffer(socket_kernel_scheduler);
                finalizar_proceso_handler(socket_kernel_scheduler, buffer_finalizar_proceso, lista_procesos);
                liberar_buffer(buffer_finalizar_proceso);
                break;
            }
            case SYSCALL_STDIN:
            {
                t_buffer *buffer_stdin = obtener_buffer(socket_kernel_scheduler);
                stdin_handler(socket_kernel_scheduler, buffer_stdin);
                liberar_buffer(buffer_stdin);
                break;
            }
            case SYSCALL_STDOUT:
            {
                t_buffer *buffer_stdout = obtener_buffer(socket_kernel_scheduler);
                stdout_handler(socket_kernel_scheduler, buffer_stdout);
                liberar_buffer(buffer_stdout);
                break;
            }
            case CREAR_SEGMENTO:
            {
                t_buffer* buffer = obtener_buffer(socket_kernel_scheduler);
                uint32_t pid = leer_uint32_de_buffer(buffer);
                uint32_t id_segmento = leer_uint32_de_buffer(buffer);
                uint32_t tamanio = leer_uint32_de_buffer(buffer);
                liberar_buffer(buffer);
                crear_segmento(socket_kernel_scheduler, pid, id_segmento, tamanio);
                break;
            }
            case ELIMINAR_SEGMENTO:
            {
                t_buffer* buffer = obtener_buffer(socket_kernel_scheduler);
                uint32_t pid = leer_uint32_de_buffer(buffer);
                uint32_t id_segmento = leer_uint32_de_buffer(buffer);
                liberar_buffer(buffer);
                eliminar_segmento(socket_kernel_scheduler, pid, id_segmento);
                break;
            }
            case VALIDAR_COMPACTACION:
            {
                ejecutar_rutina_compactacion();
                if(compactacion_por_crear_segmento){
                    crear_segmento(socket_kernel_scheduler, segmento_compactacion->pid, segmento_compactacion->id_segmento, segmento_compactacion->tamanio);
                    free(segmento_compactacion); 
                    segmento_compactacion = NULL;
                }//deberia ser antes o despues del otro op_code?
                enviar_op_code_mutex (socket_kernel_scheduler, COMPACTACION_TERMINADA, mutex_envio_ks);
                if(memoria_sistema->tamanio_libre>0){
                    enviar_op_code_mutex (socket_kernel_scheduler, HAY_MEMORIA, mutex_envio_ks);
                }
                break;
            }
            case SUSPENDER_PROCESO:
            {
                t_buffer *buffer_suspension = obtener_buffer(socket_kernel_scheduler);
                uint32_t pid_a_suspender = leer_uint32_de_buffer(buffer_suspension);
                liberar_buffer(buffer_suspension);
                suspender_proceso_handler(pid_a_suspender);
                break;
            }
            case DES_SUSPENDER_PROCESO:
            {
                t_buffer *buffer_desuspension = obtener_buffer(socket_kernel_scheduler);
                uint32_t pid_a_desuspender = leer_uint32_de_buffer(buffer_desuspension);
                liberar_buffer(buffer_desuspension);
                desuspender_proceso_handler(pid_a_desuspender);
                break;
            }
            case FIN_BSOD:
            {
                log_info(logger, "Termino el BSOD");
                exit(EXIT_FAILURE);
            }
            case HANDSHAKE_ERROR:
                log_error(logger, "Se desconectó el kernel scheduler");
                close(socket_kernel_scheduler);
                return;

            default:
                log_error(logger, "Operacion desconocida kernel scheduler");
                break;
            }
    }
}

/**
 * @brief hace el trabajo relacionado al op_code del nombre
 *
 * @param socket_cliente con quien se comunica
 * @param buffer del paquete a deserializar
 * @param basepath variable global
 * @param lista_procesos variable global
 * @param logger variable global
 */
void obtener_path_handler(int socket_cliente, t_buffer *buffer)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    uint32_t len_path;
    char *path = leer_string_de_buffer(buffer, &len_path);
    t_pcb_memoria *procesoNuevo = crear_proceso(pid, path, basepath, logger);
    if (procesoNuevo != NULL)
    {
        // seccion critica
        pthread_mutex_lock(&mutex_procesos);
        log_debug(logger, "Entre a la zona critica");
        list_add(lista_procesos, procesoNuevo);
        pthread_mutex_unlock(&mutex_procesos);
        log_debug(logger, "se agrego proceso, pid %u, a la lista de procesos", pid);
        enviar_paquete_con_pid_mutex (socket_cliente, PROCESO_CREADO, pid, mutex_envio_ks);
    }
    else
    {
        log_debug(logger, "algo fallo en la creacion del proceso");
        enviar_paquete_con_pid_mutex (socket_cliente, HANDSHAKE_ERROR, pid, mutex_envio_ks);
    }
    free(path);
}

/**
 * @brief hace el envio de un op_code, bloquea el mutex_envio_ks
 *
 * @param socket_cliente a quien se lo envia
 * @param codigo el op_code
 */
void enviar_op_code_mutex (int socket_cliente, op_code codigo, pthread_mutex_t mutex)
{
    int bytes_enviados;
    pthread_mutex_lock(&mutex);
    bytes_enviados = send(socket_cliente, &codigo, sizeof(op_code), 0);
    pthread_mutex_unlock(&mutex);
    if (bytes_enviados == -1)
    {
        perror("ERROR: No se pudo enviar el codigo de operación");
        return;
    }
}

/**
 * @brief hace el envio de un op_code
 *
 * @param socket_cliente a quien se lo envia
 * @param codigo el op_code
 */
void enviar_op_code(int socket_cliente, op_code codigo)
{
    int bytes_enviados;
    bytes_enviados = send(socket_cliente, &codigo, sizeof(op_code), 0);
    if (bytes_enviados == -1)
    {
        perror("ERROR: No se pudo enviar el codigo de operación");
        return;
    }
}
/**
 * @brief envia un paquete que tiene el pid que pasas, bloquea el mutex
 * 
 * @param socket_cliente 
 * @param codigo 
 * @param pid 
 */
void enviar_paquete_con_pid_mutex (int socket_cliente, op_code codigo, uint32_t pid, pthread_mutex_t mutex){
    t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(buffer_envio, pid);
    t_paquete* paquete_envio = crear_paquete (codigo);
    paquete_envio->buffer = buffer_envio;
    pthread_mutex_lock(&mutex);
    enviar_paquete(paquete_envio, socket_cliente);
    pthread_mutex_unlock(&mutex);
    eliminar_paquete(paquete_envio);
}

/**
 * @brief envia un paquete que tiene el pid que pasas
 * 
 * @param socket_cliente 
 * @param codigo 
 * @param pid 
 */
void enviar_paquete_con_pid (int socket_cliente, op_code codigo, uint32_t pid){
    t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(buffer_envio, pid);
    t_paquete* paquete_envio = crear_paquete (codigo);
    paquete_envio->buffer = buffer_envio;
    enviar_paquete(paquete_envio, socket_cliente);
    eliminar_paquete(paquete_envio);
}

/**
 * @brief Finaliza un proceso
 *
 * @param socket_kernel_scheduler
 * @param buffer
 * @param lista_procesos
 */

void finalizar_proceso_handler(int socket_kernel_scheduler,t_buffer *buffer,t_list *lista_procesos)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    t_pcb_memoria *pcb = NULL;
    int indice = -1;
    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&memoria_sistema->mutex);
    int cantidad = list_size(lista_procesos);
    for(int i = 0; i < cantidad; i++)
    {
        t_pcb_memoria *actual = list_get(lista_procesos, i);
        if(actual->pid == pid)
        {
            pcb = actual;
            indice = i;
            break;
        }
    }
    if(pcb == NULL)
    {
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID no encontrado");
        enviar_op_code_mutex(socket_kernel_scheduler, HANDSHAKE_ERROR, mutex_envio_ks);
        return;
    }
    pthread_mutex_lock(&pcb->mutex_t_pcb_memoria);
    bool tenia_segmentos = (list_size(pcb->tabla_de_segmentos)>0);
    while(list_size(pcb->tabla_de_segmentos) > 0)
    {
        segmento_t* segmento = list_remove(pcb->tabla_de_segmentos, 0);
        liberar_segmento(segmento);
    }
    consolidar_huecos();
    list_remove(lista_procesos, indice);
    pthread_mutex_unlock(&pcb->mutex_t_pcb_memoria);
    pthread_mutex_unlock(&memoria_sistema->mutex);
    destruir_proceso(pcb); //Para asegurarte de que no lo este modificando otro hilo
    pthread_mutex_unlock(&mutex_procesos);
    log_debug(logger, "## PID: %d - Proceso Finalizado", pid);
    if(tenia_segmentos){
        enviar_op_code_mutex(socket_kernel_scheduler, HAY_MEMORIA, mutex_envio_ks);
    }
}



void stdin_handler(int socket_cliente, t_buffer *buffer_stdin){
    uint32_t pid = leer_uint32_de_buffer(buffer_stdin);
    uint32_t longitud;
    char* caracteres_leidos = leer_string_de_buffer(buffer_stdin, &longitud);
    uint32_t direccion_fisica = leer_uint32_de_buffer(buffer_stdin);
    escritura_memory_stick_general_mutex(pid, direccion_fisica, longitud, caracteres_leidos);
    enviar_paquete_con_pid_mutex(socket_cliente, RESPUESTA_ESCRITURA_MEMORIA, pid, mutex_envio_ks);
    free(caracteres_leidos);
}

void stdout_handler(int socket_cliente, t_buffer *buffer_stdout){
    uint32_t pid = leer_uint32_de_buffer(buffer_stdout);
    uint32_t tamanio = leer_uint32_de_buffer(buffer_stdout);
    uint32_t direccion_fisica = leer_uint32_de_buffer(buffer_stdout);

    void* datos_leidos = malloc(tamanio);
    if (datos_leidos == NULL){
        log_error(logger, "Fallo Malloc en STDOUT");
        exit(EXIT_FAILURE); 
    }
    lectura_memory_stick_general_mutex(pid, direccion_fisica, tamanio, datos_leidos);
    t_paquete *paquete = crear_paquete(RESPUESTA_LECTURA_MEMORIA);
    t_buffer *buffer = crear_buffer((sizeof(uint32_t) * 2) + tamanio);
    agregar_uint32_a_buffer(buffer, pid);
    agregar_string_a_buffer(buffer, tamanio, (char*) datos_leidos);
    paquete->buffer = buffer;
    pthread_mutex_lock(&mutex_envio_ks);
    enviar_paquete(paquete, socket_cliente);
    pthread_mutex_unlock(&mutex_envio_ks);
    eliminar_paquete(paquete);
    if(datos_leidos != NULL){
        free(datos_leidos);
    }
}

void suspender_proceso_handler(uint32_t pid){
    log_debug(logger, "inicia suspension");
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria *pcb = buscar_en_lista_por_pid(lista_procesos, pid);
    if(pcb==NULL) {
        log_error(logger, "No se encontro el pcb en la lista con pid %d", pid);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }
    int tamanio_tabla_segmentos = list_size(pcb->tabla_de_segmentos);
    for(int i = 0; i<tamanio_tabla_segmentos; i++){
        segmento_t *segmento_actual = list_get(pcb->tabla_de_segmentos, i);

        void *buffer = malloc(segmento_actual->tamanio);
        if(buffer !=NULL){
            lectura_memory_stick_general_mutex(pid, segmento_actual->base, segmento_actual->tamanio, buffer);
            enviar_segmento_a_swap(segmento_actual, buffer);       
            free(buffer);
        }
    }
    pthread_mutex_unlock(&mutex_procesos);
    pthread_mutex_lock(&memoria_sistema->mutex);
    consolidar_huecos();
    pthread_mutex_unlock(&memoria_sistema->mutex);
    enviar_op_code_mutex(socket_kernel_scheduler, HAY_MEMORIA, mutex_envio_ks);
}

void desuspender_proceso_handler(uint32_t pid){
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria* pcb = buscar_en_lista_por_pid(lista_procesos, pid);
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID %d no encontrado para desuspender.\n", pid);
        return;
    }
    bool exito_total = true;

    int tamanio_tabla_segmentos = list_size(pcb->tabla_de_segmentos);
    for (int i = 0; i < tamanio_tabla_segmentos; i++) {
        segmento_t* segmento = list_get(pcb->tabla_de_segmentos, i);
        
        if (segmento->esta_en_swap) {
            if (!traer_segmento_de_swap(segmento)) {
                exito_total = false;
                break; 
            }
        }
    }
    pthread_mutex_unlock(&mutex_procesos);
    op_code codigo = DES_SUSPENSION_OK;
    if(!exito_total) codigo = DES_SUSPENSION_NEGADA;
    enviar_paquete_con_pid_mutex (socket_kernel_scheduler, codigo, pid, mutex_envio_ks);
}
