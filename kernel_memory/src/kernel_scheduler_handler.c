#include "../include/handlers.h"


void atender_kernel_scheduler(int socket_kernel_scheduler)
{
    while (1)
    {
       /* t_paquete* paquete = llenar_paquete_para_deserializar(socket_kernel_scheduler);

        if (paquete == NULL)
        {
            log_error(logger, "Kernel Scheduler desconectado");
            close(socket_kernel_scheduler);
            return;
        }
        */
        op_code codigo_operacion = recibir_operacion(socket_kernel_scheduler);
        switch (/*paquete->*/codigo_operacion)
        {
            case OBTENER_PATH:
	            t_buffer * buffer_obtener_path = obtener_buffer(socket_kernel_scheduler);
                obtener_path_handler (socket_kernel_scheduler, buffer_obtener_path, basepath, logger);
                liberar_buffer(buffer_obtener_path);
                break;

            case FINALIZAR_PROCESO:
	            t_buffer * buffer_finalizar_proceso = obtener_buffer(socket_kernel_scheduler);
                finalizar_proceso_handler(socket_kernel_scheduler, buffer_finalizar_proceso, lista_procesos);
                liberar_buffer(buffer_finalizar_proceso);
                break;

            case ENVIAR_MOCK:
                uint32_t valor_fijo = 5;
                t_buffer *buffer_envio = crear_buffer(sizeof(uint32_t));
                agregar_uint32_a_buffer(buffer_envio, valor_fijo);
                t_paquete *paquete_envio= crear_paquete(ENVIAR_MOCK);
                paquete_envio->buffer = buffer_envio;
                enviar_paquete(paquete_envio, socket_kernel_scheduler);
                eliminar_paquete(paquete_envio);

            case SYSCALL_STDIN:
                usleep(2000);
                enviar_op_code(socket_kernel_scheduler, SYSCALL_STDIN);
                break;

            case SYSCALL_STDOUT:
                usleep(2000);
                enviar_op_code(socket_kernel_scheduler, SYSCALL_STDOUT);
                break;

            case HANDSHAKE_ERROR:
                log_error(logger, "Handshake inváldo. Se desconectó el kernel scheduler");
                //eliminar_paquete(paquete);
                close(socket_kernel_scheduler);
                return;

            default:
                log_error(logger, "Operacion desconocida kernel scheduler");
                break;
        }

        //eliminar_paquete(paquete);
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
void obtener_path_handler (int socket_cliente, t_buffer *buffer, char* basepath, t_log* logger){
    uint32_t pid = leer_uint32_de_buffer(buffer);
    uint32_t len_path;
    char* path = leer_string_de_buffer(buffer, &len_path);
    t_pcb_memoria* procesoNuevo = crear_proceso (pid, path, basepath, logger);
    if (procesoNuevo != NULL){
        //seccion critica 
        pthread_mutex_lock(&mutex_procesos);
        log_info(logger, "Entre a la zona critica");
        list_add (lista_procesos, procesoNuevo);
        pthread_mutex_unlock(&mutex_procesos);
        log_info(logger, "se agrego proceso, pid %u, a la lista de procesos", pid);
        enviar_op_code(socket_cliente, HANDSHAKE_OK);
    }
    else{
        log_info(logger, "algo fallo en la creacion del proceso");
        enviar_op_code( socket_cliente, HANDSHAKE_ERROR);
    }
            free(path);
}


/**
 * @brief hace el envio de un op_code
 * 
 * @param socket_cliente a quien se lo envia
 * @param codigo el op_code
 */
void enviar_op_code(int socket_cliente, op_code codigo){
    int bytes_enviados = send(socket_cliente, &codigo, sizeof(op_code), 0);
    if (bytes_enviados == -1) {
        perror("ERROR: No se pudo enviar el codigo de operación");
    } 
}


/**
 * @brief Finaliza un proceso 
 * 
 * @param socket_kernel_scheduler
 * @param buffer
 * @param lista_procesos
 */



void finalizar_proceso_handler(int socket_kernel_scheduler, t_buffer* buffer,  t_list* lista_procesos)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    t_pcb_memoria* pcb = NULL;
    int indice = -1;
    pthread_mutex_lock(&mutex_procesos);
    int cantidad = list_size(lista_procesos);
    for (int i = 0; i < cantidad; i++)
    {
        t_pcb_memoria* actual = list_get(lista_procesos, i);
        if (actual->pid == pid)
        {
            pcb = actual;
            indice = i;
            break;
        }
    }
    if (pcb == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger,"PID no encontrado");
        return;
    }
    list_remove(lista_procesos, indice);
    pthread_mutex_unlock(&mutex_procesos);
    destruir_proceso(pcb);
    log_info(logger,"## PID: %d - Proceso Finalizado",pid);
    enviar_op_code(socket_kernel_scheduler, PROCESO_FINALIZADO);
}

t_buffer* obtener_buffer (int socket_kernel_scheduler){
    uint32_t size = recibir_uint32(socket_kernel_scheduler);
	t_buffer* buffer = crear_buffer(size);
	int resultado = recv(socket_kernel_scheduler, buffer->stream, size, MSG_WAITALL);
    return buffer;
}