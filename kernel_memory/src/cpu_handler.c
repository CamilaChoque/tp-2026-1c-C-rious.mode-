#include "../include/handlers.h"

void atender_cpu(int socket_cpu)
{

    while (1)
    {
        op_code codigo_operacion = recibir_operacion(socket_cpu);
        switch (codigo_operacion)
        {
        case OBTENER_CONTEXTO:
            t_buffer *buffer_obtener_contexto = obtener_buffer(socket_cpu);
            obtener_contexto_handler(socket_cpu, buffer_obtener_contexto, lista_procesos);
            liberar_buffer(buffer_obtener_contexto);
            break;

        case ACTUALIZAR_CONTEXTO:
            t_buffer *buffer_actualizar_contexto = obtener_buffer(socket_cpu);
            actualizar_contexto_handler(buffer_actualizar_contexto, lista_procesos);
            liberar_buffer(buffer_actualizar_contexto);
            break;

        case OBTENER_INSTRUCCION:
            t_buffer *buffer_obtener_instruccion = obtener_buffer(socket_cpu);
            usleep(delay_instruccion * 1000); //nos pasan en milisegundos y la funcion recibe en microsegundos
            enviar_instruccion_handler(socket_cpu, buffer_obtener_instruccion, lista_procesos);
            liberar_buffer(buffer_obtener_instruccion);
            break;

        case HANDSHAKE_ERROR:
            log_error(logger, "Se desconectó la CPU");
            close(socket_cpu);
            return;

        default:
            log_error(logger, "Operacion desconocida CPU");
            break;
        }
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
    log_debug(logger, "CPU pidió contexto");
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
    liberar_contexto(contexto);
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
    uint32_t pc = leer_uint32_de_buffer(buffer); // pcb->registros.pc;

    if (pc > list_size(pcb->instrucciones))
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PC fuera de rango - PID: %d", pid);
        enviar_op_code(socket_cpu, INSTRUCCION_FUERA_DE_RANGO);
        return;
    }

    char *instruccion = list_get(pcb->instrucciones, pc);
    pthread_mutex_unlock(&mutex_procesos);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
    uint32_t len = strlen(instruccion);
    t_buffer *buffer_envio = crear_buffer(sizeof(uint32_t) + len);
    agregar_string_a_buffer(buffer_envio, len, instruccion);
    op_code envio = ENVIAR_INSTRUCCION;
    if (pc == list_size(pcb->instrucciones)){envio = ULTIMA_INSTRUCCION;}
    t_paquete *paquete = crear_paquete(envio);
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
        liberar_contexto(contexto_recibido);
        return;
    }
    memcpy(pcb->registros, contexto_recibido->registros, sizeof(t_registros));
    actualizar_segmentos_con_contexto(contexto_recibido->tabla_segmentos->segmentos, pcb);
    pthread_mutex_unlock(&mutex_procesos);
    log_debug(logger, "## PID: %d - Contexto Actualizado", contexto_recibido->pid);
    liberar_contexto(contexto_recibido);
}

void* transformar_segmento_para_cpu (void* segmento_original){
    if (segmento_original == NULL) return NULL;

    segmento_t* seg_original = (segmento_t*) segmento_original;
    t_segmento* seg_externo = malloc(sizeof(t_segmento));
    
    if (seg_externo == NULL) return NULL; 

    seg_externo->id = seg_original->id_segmento;
    seg_externo->base = seg_original->base;
    seg_externo->limite = seg_original->base + seg_original->tamanio - 1;

    return (void*) seg_externo;
}

t_list* crear_lista_segmentos_para_cpu (t_list* tabla_de_segmentos){
    t_list* nueva_lista = list_map(tabla_de_segmentos, transformar_segmento_para_cpu);
    return nueva_lista;
}

void liberar_contexto(t_contexto* contexto){
    list_destroy_and_destroy_elements(contexto->tabla_segmentos->segmentos, free);
    free(contexto->tabla_segmentos);
    free(contexto->registros);
    free(contexto);
}

void actualizar_segmentos_con_contexto(t_list* lista_seg_cpu, t_pcb_memoria* pcb){

    if (lista_seg_cpu == NULL || pcb == NULL) return;

    int tamanio_lista = list_size(lista_seg_cpu);

    for(int i = 0; i<tamanio_lista; i++){
        t_segmento* seg_cpu = list_get(lista_seg_cpu, i);
        segmento_t* seg_km = buscar_segmento_por_id(pcb, seg_cpu->id);

        if (seg_km == NULL) continue;

        seg_km->base = seg_cpu->base;
        seg_km->tamanio = seg_cpu->limite - seg_cpu->base + 1 ;
    }
}