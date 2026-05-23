#include "../include/handlers.h"

void atender_cpu(int socket_cpu)
{

    while (1)
    {
        /* t_paquete *paquete = llenar_paquete_para_deserializar(socket_cpu);

        if (paquete == NULL)
        {
            log_error(logger, "CPU desconectada");
            close(socket_cpu);
            return;
        } */

        op_code codigo_operacion = recibir_operacion(socket_cpu);
        switch (codigo_operacion)
        {
        case OBTENER_CONTEXTO:
            t_buffer * buffer_obtener_contexto = obtener_buffer (socket_cpu);
            obtener_contexto_handler(socket_cpu, buffer_obtener_contexto, lista_procesos);
            break;

        case ACTUALIZAR_CONTEXTO:
            t_buffer * buffer_actualizar_contexto = obtener_buffer (socket_cpu);
            actualizar_contexto_handler(buffer_actualizar_contexto, lista_procesos);
            break;

        case OBTENER_INSTRUCCION:
            t_buffer * buffer_obtener_instruccion = obtener_buffer (socket_cpu);            
            enviar_instruccion_handler(socket_cpu, buffer_obtener_instruccion, lista_procesos);
            break;

        case HANDSHAKE_ERROR:
            log_error(logger, "Se desconectó la CPU");
            // eliminar_paquete(paquete);
            close(socket_cpu);
            return;

        default:
            log_error(logger, "Operacion desconocida CPU");
            break;
        }

        // eliminar_paquete(paquete);
    }
}

/**
 * @brief funcion encargada de responder a obtener_contexto
 *
 * @param socket_cliente socket del kernel scheduler
 * @param buffer de datos que recibio
 * @param lista_procesos global
 */
void obtener_contexto_handler(int socket_cliente, t_buffer *buffer, t_list *lista_procesos)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    log_info(logger, "CPU pidió contexto");
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria *auxiliar = buscar_en_lista_por_pid(lista_procesos, pid);
    if (auxiliar == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID no encontrado");
        return;
    }
    t_contexto *contexto = armar_contexto_con_pcb(auxiliar);
    pthread_mutex_unlock(&mutex_procesos);
    enviar_contexto(socket_cliente, contexto);
    free(contexto);
}

/**
 * @brief realiza lo pedido por enviar instruccion
 *
 * @param socket_cpu
 * @param buffer
 * @param lista_procesos
 */
void enviar_instruccion_handler(int socket_cpu, t_buffer *buffer, t_list *lista_procesos)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria *pcb = buscar_en_lista_por_pid(lista_procesos, pid);
    if (pcb == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID no encontrado");
        return;
    }
    uint32_t pc = pcb->registros.pc;
    if (pc >= list_size(pcb->instrucciones))
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PC fuera de rango - PID: %d", pid);
        return;
    }
    char *instruccion = list_get(pcb->instrucciones, pc);
    pthread_mutex_unlock(&mutex_procesos);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
    uint32_t len = strlen(instruccion);
    t_buffer *buffer_envio = crear_buffer(sizeof(uint32_t) + len);
    agregar_string_a_buffer(buffer_envio, len, instruccion);
    t_paquete *paquete = crear_paquete(ENVIAR_INSTRUCCION);
    paquete->buffer = buffer_envio;
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}

void enviar_contexto(int socket_cpu, t_contexto *contexto)
{
    t_buffer *buffer = serializar_contexto(contexto);
    op_code op = ENVIAR_CONTEXTO;

    t_paquete *paquete = crear_paquete(op);
    paquete->buffer = buffer;

    enviar_paquete(paquete, socket_cpu);

    eliminar_paquete(paquete);
}
/**
 * @brief Actualiza el contexto de ejecución de un proceso recibido desde CPU
 *
 * @param buffer
 * @param lista_procesos
 */

void actualizar_contexto_handler(t_buffer *buffer, t_list *lista_procesos)
{
    t_contexto *contexto_recibido = deserializar_contexto(buffer);
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria *pcb = buscar_en_lista_por_pid(lista_procesos, contexto_recibido->pid);
    if (pcb == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID no encontrado al actualizar contexto");
        free(contexto_recibido->registros);
        free(contexto_recibido);
        return;
    }
    pcb->registros = *(contexto_recibido->registros);
    pthread_mutex_unlock(&mutex_procesos);
    log_info(logger, "## PID: %d - Contexto Actualizado", contexto_recibido->pid);
    free(contexto_recibido->registros);
    free(contexto_recibido);
}
