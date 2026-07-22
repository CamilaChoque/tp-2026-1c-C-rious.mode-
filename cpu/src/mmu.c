#include "../include/mmu.h"

int mmu_traducir(uint32_t direccion_logica, size_t tam_a_operar)
{
    int num_segmento = direccion_logica / g_tam_max_segmento;
    int desplazamiento = direccion_logica % g_tam_max_segmento;

    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger, "## PID: %d - Traduciendo: Segmento %d Desplazamiento %d", g_pid_en_ejecucion, num_segmento, desplazamiento);
    pthread_mutex_unlock(&g_mx_logg);

    t_segmento *seg = buscar_segmento_en_tabla(g_contexto->tabla_segmentos->segmentos, num_segmento);
    
    if (seg == NULL) {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "## PID: %d - Error: Segmentation Fault (SEG_FAULT) - Segmento no existe", g_pid_en_ejecucion);
        pthread_mutex_unlock(&g_mx_logg);
        return -1;
    }
    
    uint32_t dir_fisica_inicio = seg->base + desplazamiento;
    uint32_t ultimo_byte_operado = dir_fisica_inicio + tam_a_operar - 1;

    if (ultimo_byte_operado > seg->limite) {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "## PID: %d - Error: Segmentation Fault (SEG_FAULT)", g_pid_en_ejecucion);
        log_debug(logger, "## PID: %d - Intento de operar hasta el byte físico %u pero el límite es %u", 
                  g_pid_en_ejecucion, ultimo_byte_operado, seg->limite);
        pthread_mutex_unlock(&g_mx_logg);
        return -1; 
    }

    uint32_t tam_real_segmento = (seg->limite - seg->base) + 1;

    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger, "## PID: %d - Segmento %d encontrado - Base: %d - Limite: %d",
              g_pid_en_ejecucion, num_segmento, seg->base, seg->limite);
    log_debug(logger, "## PID: %d - Tamaño del Segmento: %u bytes",
              g_pid_en_ejecucion, tam_real_segmento);
    log_debug(logger, "## PID: %d - Dirección Física Obtenida: %u (operará bytes %u a %u)",
              g_pid_en_ejecucion, dir_fisica_inicio, dir_fisica_inicio, ultimo_byte_operado);
    pthread_mutex_unlock(&g_mx_logg);

    return (int)dir_fisica_inicio;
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
        pthread_mutex_lock(&g_mx_lista_memory_sticks);
        t_memory_stick *stick = list_get(lista_memory_sticks, i);
        pthread_mutex_unlock(&g_mx_lista_memory_sticks);
        uint32_t fin_stick_global = stick->base_global + stick->tamaño;

        // Verificar si la posición actual cae dentro del rango de este Memory Stick
        if (posicion_actual_global >= stick->base_global && posicion_actual_global < fin_stick_global)
        {
            uint32_t bytes_disponibles_en_stick = fin_stick_global - posicion_actual_global;
            uint32_t bytes_a_operar = (bytes_restantes < bytes_disponibles_en_stick) ? bytes_restantes : bytes_disponibles_en_stick;

            t_sub_peticion *sub = malloc(sizeof(t_sub_peticion));
            sub->memory_stick_id = stick->memory_stick_id;

            sub->direccion_fisica_global = posicion_actual_global - stick->base_global;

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
 * @brief Rutina que ejecuta cada peticion a memory stick
 * @param sub peticion a enviar
 * @param operacion tipo de operacion en memoria
 * @param buffer_datos_total datos de la solicitud
 */
void ejecutar_sub_peticion_mmu(t_sub_peticion *sub, t_mmu_op operacion, void *buffer_datos_total)
{
    // 1. Buscamos el struct del Memory Stick de forma segura
    t_memory_stick *stick = ts_obtener_struct_memory_stick(sub->memory_stick_id);
    if (stick == NULL) {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "MMU: No se encontró el Memory Stick ID %d. Abortando.", sub->memory_stick_id);
        pthread_mutex_unlock(&g_mx_logg);
        return;
    }

    // 2. Obtenemos o creamos la conexión física bajo demanda (con su Handshake interno)
    // Al ser secuencial, acá no hay riesgo de que otro hilo intente conectar en paralelo
    int socket_valido = ts_obtener_socket_memory_stick(stick->memory_stick_id);
    if (socket_valido == -1) {
        return; 
    }

    // 3. Bloqueamos el stick únicamente para garantizar el envío limpio por el descriptor de red
    pthread_mutex_lock(&stick->mx_stick);

    t_paquete *paquete;
    if (operacion == MMU_ESCRIBIR) 
    {
        paquete = crear_paquete(ESCRIBIR_DATOS);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3 + sub->tamaño_a_operar);
        agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
        agregar_uint32_a_buffer(paquete->buffer, sub->direccion_fisica_global);
        agregar_uint32_a_buffer(paquete->buffer, sub->tamaño_a_operar);
        agregar_a_buffer(paquete->buffer, (char *)buffer_datos_total + sub->offset_en_buffer_origen, sub->tamaño_a_operar);
    } 
    else // MMU_LEER
    {
        paquete = crear_paquete(LEER_DATOS);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
        agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
        agregar_uint32_a_buffer(paquete->buffer, sub->direccion_fisica_global);
        agregar_uint32_a_buffer(paquete->buffer, sub->tamaño_a_operar);
        
        // Configuramos dónde el hilo de escucha (hilo_de_conexiones_memory_stick)
        // va a depositar los bytes que vengan de la red
        stick->buffer_destino = (char*)buffer_datos_total + sub->offset_en_buffer_origen;
    }

    enviar_paquete(paquete, socket_valido);
    eliminar_paquete(paquete);

    // 4. Liberamos el caño de red del stick. El paquete ya está en viaje.
    pthread_mutex_unlock(&stick->mx_stick);
    
    // 5. Frenamos de forma sincrónica el flujo de la CPU hasta que la escucha de red
    // reciba la respuesta de este Stick específico (DATOS_LEIDOS u DATOS_ESCRITOS)
    sem_wait(&stick->sem_respuesta);

    // Verificamos si nos despertaron por desconexión
    if (!stick->esta_activo)
    {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "MMU: Error de E/S. El Memory Stick se desconectó durante la operación.");
        pthread_mutex_unlock(&g_mx_logg);
        // Abortar operacion y retornar error de red o desalojo por error de hardware
        return; 
    }
}

void enviar_solicitudes_a_sticks(t_list *lista_sub_peticiones, t_mmu_op operacion, void *buffer_datos_total)
{
    if (lista_sub_peticiones == NULL || list_is_empty(lista_sub_peticiones)) {
        return;
    }

    int cantidad_peticiones = list_size(lista_sub_peticiones);

    // Procesamos una por una, esperando que impacte la anterior antes de mandar la siguiente
    for (int i = 0; i < cantidad_peticiones; i++) 
    {
        t_sub_peticion *sub = list_get(lista_sub_peticiones, i);
        
        pthread_mutex_lock(&g_mx_logg);
        log_debug(logger, "MMU: Procesando sub-petición %d/%d sobre Stick ID %d (%d bytes)", 
                  i + 1, cantidad_peticiones, sub->memory_stick_id, sub->tamaño_a_operar);
        pthread_mutex_unlock(&g_mx_logg);

        ejecutar_sub_peticion_mmu(sub, operacion, buffer_datos_total);
    }

    // Limpieza al terminar todo el lote consolidado
    list_destroy_and_destroy_elements(lista_sub_peticiones, free);
}
