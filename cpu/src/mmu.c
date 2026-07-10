#include "../include/mmu.h"

int mmu_traducir(uint32_t direccion_logica, size_t tam_a_operar)
{
    int num_segmento = direccion_logica / g_tam_max_segmento;
    int desplazamiento = direccion_logica % g_tam_max_segmento;

    t_segmento *seg = buscar_segmento_en_tabla(g_contexto->tabla_segmentos->segmentos, num_segmento);

    if (seg == NULL || desplazamiento + tam_a_operar > seg->limite) {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "## PID: %d - Error: Segmentation Fault (SEG_FAULT)", g_pid_en_ejecucion);
        pthread_mutex_unlock(&g_mx_logg);
        return -1; 
    }

    return (int)seg->base + desplazamiento;
}

t_list *dividir_solicitudes_a_sticks(size_t tamaño_total, uint32_t num_segmento, uint32_t desplazamiento)
{
    t_list *segmentos = g_contexto->tabla_segmentos->segmentos;
    t_segmento *seg = buscar_segmento_en_tabla(segmentos, num_segmento);
    uint32_t dir_fisica_global = seg->base + desplazamiento;

    t_list *sub_peticiones = list_create();
    uint32_t bytes_restantes = tamaño_total;
    uint32_t bytes_operados = 0;
    uint32_t posicion_actual_global = dir_fisica_global;

    for (int i = 0; i < list_size(lista_memory_sticks) && bytes_restantes > 0; i++)
    {
        t_memory_stick *stick = list_get(lista_memory_sticks, i);
        uint32_t fin_stick_global = stick->base_global + stick->tamaño;

        // Verificar si la posición actual cae dentro del rango de este Memory Stick
        if (posicion_actual_global >= stick->base_global && posicion_actual_global < fin_stick_global)
        {
            uint32_t bytes_disponibles_en_stick = fin_stick_global - posicion_actual_global;
            uint32_t bytes_a_operar = (bytes_restantes < bytes_disponibles_en_stick) ? bytes_restantes : bytes_disponibles_en_stick;

            t_sub_peticion *sub = malloc(sizeof(t_sub_peticion));
            sub->memory_stick_id = stick->memory_stick_id;

            // ¡CAMBIO CLAVE!: Ahora guardamos la dirección física global directa
            sub->direccion_fisica_global = posicion_actual_global;

            sub->tamaño_a_operar = bytes_a_operar;
            sub->offset_en_buffer_origen = bytes_operados;

            list_add(sub_peticiones, sub);

            // Avanzar cursores lineales
            bytes_restantes -= bytes_a_operar;
            bytes_operados += bytes_a_operar;
            posicion_actual_global += bytes_a_operar;
        }
    }

    return sub_peticiones;
}

t_segmento *buscar_segmento_en_tabla(t_list *tabla, uint32_t num_segmento)
{
    bool _segmento_id(void *ptr)
    {
        t_segmento *segmento = (t_segmento *)ptr;
        return (segmento->id == num_segmento);
    }

    t_segmento *seg = list_find(g_contexto->tabla_segmentos->segmentos, (void *)_segmento_id);
    return seg;
}

/**
 * @brief Rutina que ejecuta cada hilo en paralelo
 * @param arg argumentos de tpo t_hilo_mmu_arg*
 */
void *hilo_envio_mmu(void* arg) 
{
    t_hilo_mmu_arg *datos = (t_hilo_mmu_arg*) arg;
    t_sub_peticion *sub = datos->sub_peticion;
    t_memory_stick *stick = datos->stick_asociado;

    // 1. Bloqueamos el stick para que otro hilo no superponga envíos en el mismo socket
    if (stick == NULL) {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "Hilo MMU: Stick desconectado o inválido. Abortando sub-petición.");
        pthread_mutex_unlock(&g_mx_logg);
        return NULL;
    }
    pthread_mutex_lock(&stick->mx_stick);

    int socket_valido = ts_obtener_socket_memory_stick(stick->memory_stick_id);
    
    if (socket_valido == -1)
    {
        pthread_mutex_unlock(&stick->mx_stick);
        return NULL; 
    }

    t_paquete *paquete;
    if (datos->operacion == MMU_ESCRIBIR) 
    {
        paquete = crear_paquete(ESCRIBIR_DATOS);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3 + sub->tamaño_a_operar);
        agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
        agregar_uint32_a_buffer(paquete->buffer, sub->direccion_fisica_global);
        agregar_uint32_a_buffer(paquete->buffer, sub->tamaño_a_operar);
        agregar_a_buffer(paquete->buffer, (char *)datos->buffer_datos_total + sub->offset_en_buffer_origen, sub->tamaño_a_operar);
    } 
    else // MMU_LEER
    {
        paquete = crear_paquete(LEER_DATOS);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
        agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
        agregar_uint32_a_buffer(paquete->buffer, sub->direccion_fisica_global);
        agregar_uint32_a_buffer(paquete->buffer, sub->tamaño_a_operar);
        
        // Le dejamos la dirección de memoria exacta al hilo receptor
        stick->buffer_destino = (char*)datos->buffer_datos_total + sub->offset_en_buffer_origen;
    }

    enviar_paquete(paquete, socket_valido);
    eliminar_paquete(paquete);

    // 2. Liberamos el stick
    pthread_mutex_unlock(&stick->mx_stick);
    
    // 3. Nos dormimos hasta que el hilo receptor del stick nos despierte
    sem_wait(&stick->sem_respuesta);
    return NULL;
}

void enviar_solicitudes_a_sticks(t_list *lista_sub_peticiones, t_mmu_op operacion, void *buffer_datos_total)
{
    if (lista_sub_peticiones == NULL || list_is_empty(lista_sub_peticiones)) return;

    int cantidad_peticiones = list_size(lista_sub_peticiones);
    pthread_t *hilos = malloc(sizeof(pthread_t) * cantidad_peticiones);
    t_hilo_mmu_arg **args = malloc(sizeof(t_hilo_mmu_arg*) * cantidad_peticiones);

    for (int i = 0; i < cantidad_peticiones; i++) 
    {
        t_sub_peticion *sub = list_get(lista_sub_peticiones, i);
        
        args[i] = malloc(sizeof(t_hilo_mmu_arg));
        args[i]->sub_peticion = sub;
        args[i]->operacion = operacion;
        args[i]->buffer_datos_total = buffer_datos_total;
        
        // Busco el struct del MS y lo retorne
        args[i]->stick_asociado = ts_obtener_struct_memory_stick(sub->memory_stick_id); 

        pthread_create(&hilos[i], NULL, hilo_envio_mmu, args[i]);
    }

    // Sincronización absoluta: Esperamos a que todos terminen
    for (int i = 0; i < cantidad_peticiones; i++) 
    {
        pthread_join(hilos[i], NULL);
        free(args[i]);
    }

    free(hilos);
    free(args);
    list_destroy_and_destroy_elements(lista_sub_peticiones, free);
}
