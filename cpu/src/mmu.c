#include "../include/mmu.h"

int mmu_traducir(uint32_t direccion_logica, size_t tam_a_operar)
{
    int num_segmento = direccion_logica / g_tam_max_segmento; [cite: 358]
    int desplazamiento = direccion_logica % g_tam_max_segmento; [cite: 359]

    t_segmento *seg = buscar_segmento_en_tabla(g_contexto->tabla_segmentos->segmentos, num_segmento);

    if (desplazamiento + tam_a_operar > seg->limite) { [cite: 363]
        log_error(logger, "## PID: %d - Error: Segmentation Fault (SEG_FAULT)", g_pid_en_ejecucion);
        // TODO: Generar SEG_FAULT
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

void enviar_solicitudes_a_sticks(t_list *lista_sub_peticiones, t_mmu_op operacion, void *buffer_datos_total)
{
    if (lista_sub_peticiones == NULL || list_is_empty(lista_sub_peticiones))
    {
        return;
    }

    // Si es una lectura, apuntamos la global al buffer destino que nos pasaron
    if (operacion == MMU_LEER)
    {
        g_buffer_consolidado_mmu = buffer_datos_total;
    }

    for (int i = 0; i < list_size(lista_sub_peticiones); i++)
    {
        t_sub_peticion *sub = list_get(lista_sub_peticiones, i);

        // Obtener el socket específico de ese Memory Stick usando tu función de búsqueda
        int socket_stick = ts_obtener_socket_memory_stick(sub->memory_stick_id);
        if (socket_stick == -1)
        {
            log_error(logger, "No se pudo conectar con el Memory Stick %d", sub->memory_stick_id);
            break;
        }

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
        else
        {
            paquete = crear_paquete(LEER_DATOS);
            paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);

            agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
            agregar_uint32_a_buffer(paquete->buffer, sub->direccion_fisica_global); // Nueva DF Global
            agregar_uint32_a_buffer(paquete->buffer, sub->tamaño_a_operar);
        }

        enviar_paquete(paquete, socket_stick);
        eliminar_paquete(paquete);

        // Bloqueamos el hilo de ejecución hasta que el kernel_memory_handler reciba la confirmación de este Stick
        sem_wait(&sem_operacion_memoria);
    }

    // Limpieza de la global al finalizar el lote
    list_destroy_and_destroy_elements(lista_sub_peticiones, free);
    g_buffer_consolidado_mmu = NULL;
}
