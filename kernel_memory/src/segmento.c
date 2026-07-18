#include "../include/segmento.h"



/**
 * @brief Busca un hueco libre utilizando el algoritmo configurado.
 * @param tamanio 
 * @return hueco_t* Puntero si existe uno adecuado, NULL Si no se encuentra.
 */

hueco_t* buscar_hueco_libre(uint32_t tamanio)
{
    if(strcmp(estrategia_alojamiento, "BEST") == 0)
    {
        return buscar_hueco_best_fit(tamanio);
    }
    if(strcmp(estrategia_alojamiento, "WORST") == 0)
    {
        return buscar_hueco_worst_fit(tamanio);
    }
    log_error(logger,"Algoritmo de asignacion invalido: %s", estrategia_alojamiento);
    return NULL;
}


/**
 * @brief Reserva espacio dentro de un hueco libre.
 * @param hueco 
 * @param tamanio 
 */

void reservar_hueco(hueco_t* hueco, uint32_t tamanio){
    if(hueco == NULL)
    {
        return;
    }
    if(hueco->tamanio == tamanio) 
    {
        int cantidad_huecos = list_size(memoria_sistema->lista_huecos);
        for(int i = 0; i < cantidad_huecos; i++)
        {
            if(list_get(memoria_sistema->lista_huecos, i) == hueco)
            {
                list_remove(memoria_sistema->lista_huecos, i);
                break;
            }
        }
        free(hueco);
    }
    else
    {
        hueco->base += tamanio;
        hueco->tamanio -= tamanio;
    }
}

/**
 * @brief Crea e inicializa la estructura de un segmento
 * @param pid
 * @param id_segmento 
 * @param base 
 * @param tamanio 
 * @return segmento_t* Puntero al segmento creado.
 */

segmento_t* crear_estructura_segmento(uint32_t pid, uint32_t id_segmento, uint32_t base, uint32_t tamanio)
{
    segmento_t* nuevo_segmento = malloc(sizeof(segmento_t));
    if(nuevo_segmento == NULL)
    {
        return NULL;
    }
    nuevo_segmento->pid = pid;
    nuevo_segmento->id_segmento = id_segmento;
    nuevo_segmento->base = base;
    nuevo_segmento->tamanio = tamanio;
    nuevo_segmento->esta_en_swap = false;
    nuevo_segmento->cantidad_bloques_swap = 0;
    nuevo_segmento->bloques_swap = NULL;
    pthread_mutex_init(&nuevo_segmento->mutex_segmento, NULL);
    return nuevo_segmento;
}


/**
 * @brief Agrega un segmento a la tabla de segmentos de un proceso.
 * @param proceso 
 * @param segmento 
 */

void agregar_segmento_a_tabla(t_pcb_memoria* proceso, segmento_t* segmento)
{
    if(proceso == NULL || segmento == NULL)
    {
        return;
    }
    list_add(proceso->tabla_de_segmentos, segmento);
}


/**
 * @brief Agrega un segmento a la lista global del sistema. Se va a utilizar luego en el algoritmo de compactacion
 * @param segmento 
 */

void agregar_segmento_lista_global(segmento_t* segmento)
{
    if(segmento == NULL)
    {
        return;
    }
    list_add(memoria_sistema->lista_global_segmentos, segmento);
}



/**
 * @brief Descuenta memoria libre del sistema //esto debe estar dentro de la seccion critica

 * @param tamanio 
 */
void actualizar_memoria_libre(uint32_t tamanio)
{
    memoria_sistema->tamanio_libre -= tamanio;
}



/**
 * @brief Busca un hueco utilizando el algoritmo Best Fit, selecciona el hueco más pequeño que pueda contener el segmento solicitado
 * @param tamanio 
 * @return hueco_t* Hueco seleccionado o NULL si no existe
 */

hueco_t* buscar_hueco_best_fit(uint32_t tamanio)
{
    hueco_t* mejor_hueco = NULL;
    int cantidad_huecos = list_size(memoria_sistema->lista_huecos);
    for(int i = 0; i < cantidad_huecos; i++)
    {
        hueco_t* hueco_actual = list_get(memoria_sistema->lista_huecos, i);
        if(hueco_actual->tamanio >= tamanio)
        {
            //no existe una opción mejor
            if(hueco_actual->tamanio == tamanio)
            {
                return hueco_actual;
            }
            if(mejor_hueco == NULL)
            {
                mejor_hueco = hueco_actual;
            }
            else if(hueco_actual->tamanio < mejor_hueco->tamanio)
            {
                mejor_hueco = hueco_actual;
            }
        }
    }
    return mejor_hueco;
}



/**
 * @brief Busca un hueco utilizando el algoritmo Worst Fit, selecciona el hueco más grande disponible
 * @param tamanio 
 * @return hueco_t*
 */

hueco_t* buscar_hueco_worst_fit(uint32_t tamanio)
{
    hueco_t* peor_hueco = NULL;
    int cantidad_huecos = list_size(memoria_sistema->lista_huecos);
    for(int i = 0; i < cantidad_huecos; i++)
    {
        hueco_t* hueco_actual = list_get(memoria_sistema->lista_huecos, i);
        if(hueco_actual->tamanio >= tamanio)
        {
            if(peor_hueco == NULL)
            {
                peor_hueco = hueco_actual;
            }
            else if(hueco_actual->tamanio > peor_hueco->tamanio)
            {
                peor_hueco = hueco_actual;
            }
        }
    }
    return peor_hueco;
}

//verificar si aun la necesito, la habia pensado para ectura y escritura
/**
 * @brief Busca un segmento dentro de la tabla de segmentos de un proceso
 * @param proceso
 * @param id_segmento
 * @return segmento_t*
 */

segmento_t* buscar_segmento_por_id(t_pcb_memoria* proceso, uint32_t id_segmento)
{
    if(proceso == NULL)
    {
        return NULL;
    }
    int cantidad_segmentos = list_size(proceso->tabla_de_segmentos);
    for(int i = 0; i < cantidad_segmentos; i++)
    {
        segmento_t* segmento_actual = list_get(proceso->tabla_de_segmentos, i);
        if(segmento_actual->id_segmento == id_segmento)
        {
            return segmento_actual;
        }
    }
    return NULL;
}


/**
 * @brief Elimina un segmento de la lista global.
 * @param segmento
 */

void eliminar_segmento_lista_global(segmento_t* segmento)
{
    int cantidad_segmentos = list_size(memoria_sistema->lista_global_segmentos);
    for(int i = 0; i < cantidad_segmentos; i++)
    {
        if(list_get(memoria_sistema->lista_global_segmentos, i) == segmento)
        {
            list_remove(memoria_sistema->lista_global_segmentos, i);
            return;
        }
    }
}


/**
 * @brief Actualiza la memoria libre al liberar un segmento.
 * @param tamanio
 */

void liberar_memoria(uint32_t tamanio)
{
    memoria_sistema->tamanio_libre += tamanio;
}


//Crear segmento 

void crear_segmento(int socket_kernel_scheduler, uint32_t pid, uint32_t id_segmento,uint32_t tamanio)
{
    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&memoria_sistema->mutex);
    log_debug(logger, "CREAR_SEGMENTO -> PID=%u ID=%u TAM=%u MAX_SEG=%u LIBRE=%u TOTAL=%u", pid, id_segmento, tamanio, tamanio_maximo_segmento, memoria_sistema->tamanio_libre, memoria_sistema->tamanio_total);
    // Verifico si el tamaño que piden es mayor al tamaño máximo de segmento
    log_debug(logger,"Comparando TAM(%u) > MAX_SEG(%u)", tamanio, tamanio_maximo_segmento);
    if(tamanio > tamanio_maximo_segmento)
    {
        log_error(logger,"El segmento solicitado supera SEGMENT_MAX_SIZE");
        enviar_paquete_con_pid_mutex(socket_kernel_scheduler, MEMORIA_INSUFICIENTE, pid, mutex_envio_ks);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }
    
    //verifico si el tamaño que piden es mayor al que tengo en memoria
    log_debug(logger, "Comparando TAM(%u) > TOTAL(%u)", tamanio, memoria_sistema->tamanio_total);
    log_debug(logger, "Crear segmento -> solicitado=%u total=%u libre=%u", tamanio, memoria_sistema->tamanio_total, memoria_sistema->tamanio_libre);
    if(tamanio > memoria_sistema->tamanio_total)
    {
        log_error(logger, "Segmento mayor al tamaño total de memoria");
        enviar_paquete_con_pid_mutex(socket_kernel_scheduler, MEMORIA_INSUFICIENTE, pid, mutex_envio_ks);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }

    if(tamanio > memoria_sistema->tamanio_libre){
        log_error(logger, "El tamanio del segmento es mayor al espacio libre: %u > %u", tamanio, memoria_sistema->tamanio_libre);
        enviar_paquete_con_pid_mutex(socket_kernel_scheduler, MEMORIA_INSUFICIENTE, pid, mutex_envio_ks);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }
    log_debug(logger, "Buscando hueco para TAM=%u. Huecos disponibles=%d", tamanio, list_size(memoria_sistema->lista_huecos));

    //busco hueco disponible
    debug_huecos();
    hueco_t* hueco_libre = buscar_hueco_libre(tamanio);
     if(hueco_libre != NULL)
    {
        log_debug(logger, "Hueco encontrado BASE=%u TAM=%u", hueco_libre->base, hueco_libre->tamanio);
        uint32_t base_segmento = hueco_libre->base;
        reservar_hueco( hueco_libre, tamanio);
        t_pcb_memoria* proceso = buscar_en_lista_por_pid(lista_procesos, pid);
        if(proceso == NULL)
        {
            pthread_mutex_unlock(&memoria_sistema->mutex);
            pthread_mutex_unlock(&mutex_procesos);
            log_error(logger, "PID %u inexistente", pid);
            return;
        }
        segmento_t* nuevo_segmento = crear_estructura_segmento(pid, id_segmento, base_segmento, tamanio);
        pthread_mutex_lock(&proceso->mutex_t_pcb_memoria);
        agregar_segmento_a_tabla(proceso,nuevo_segmento);
        pthread_mutex_unlock(&proceso->mutex_t_pcb_memoria);
        agregar_segmento_lista_global(nuevo_segmento);
        actualizar_memoria_libre(tamanio);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        log_info(logger, "## PID: %u - Segmento Creado %u - Tamaño: %u", pid, id_segmento, tamanio);
        enviar_paquete_con_pid_mutex (socket_kernel_scheduler, SEGMENTO_CREADO, pid, mutex_envio_ks);
        return;
    }
    // si no hay hueco contiguo disponible 
    if(memoria_sistema->tamanio_libre >= tamanio)
    {
        log_debug(logger, "Hay memoria libre suficiente (%u) pero fragmentada. Solicito compactacion.", memoria_sistema->tamanio_libre);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        segmento_compactacion = crear_estructura_segmento(pid, id_segmento, 0, tamanio);
        compactacion_por_crear_segmento = true;
        enviar_paquete_con_pid_mutex(socket_kernel_scheduler, SOLICITUD_COMPACTACION, pid, mutex_envio_ks);
        return;
    }
    pthread_mutex_unlock(&memoria_sistema->mutex);
    pthread_mutex_unlock(&mutex_procesos);
    enviar_paquete_con_pid_mutex(socket_kernel_scheduler, MEMORIA_INSUFICIENTE, pid, mutex_envio_ks);
}

/**
 * @brief Elimina un segmento de un proceso.
 * @param socket_kernel_scheduler
 * @param pid
 * @param id_segmento
 */

void eliminar_segmento(int socket_kernel_scheduler,uint32_t pid,uint32_t id_segmento)
{
    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&memoria_sistema->mutex);
    t_pcb_memoria* proceso = buscar_en_lista_por_pid(lista_procesos, pid);
    if(proceso == NULL)
    {
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }
    pthread_mutex_lock(&proceso->mutex_t_pcb_memoria);
    segmento_t* segmento = buscar_segmento_por_id(proceso, id_segmento);
    if(segmento == NULL)
    {
        pthread_mutex_unlock(&proceso->mutex_t_pcb_memoria);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        pthread_mutex_unlock(&mutex_procesos);
        return;
    }
    eliminar_segmento_lista_local(segmento, proceso);
    liberar_segmento(segmento);
    consolidar_huecos();
    pthread_mutex_unlock(&proceso->mutex_t_pcb_memoria);
    pthread_mutex_unlock(&memoria_sistema->mutex);
    pthread_mutex_unlock(&mutex_procesos);
    enviar_paquete_con_pid_mutex(socket_kernel_scheduler, SEGMENTO_ELIMINADO, pid, mutex_envio_ks);
    enviar_op_code_mutex(socket_kernel_scheduler, HAY_MEMORIA, mutex_envio_ks);
}

void eliminar_segmento_lista_local(segmento_t* segmento, t_pcb_memoria* pcb){
    int cantidad_segmentos = list_size(pcb->tabla_de_segmentos);
    for(int i = 0; i < cantidad_segmentos; i++){
        segmento_t* seg_auxiliar = list_get(pcb->tabla_de_segmentos, i);
        if(seg_auxiliar->id_segmento == segmento->id_segmento){
            list_remove(pcb->tabla_de_segmentos, i);
            break;
        }
    }
}

void debug_huecos(){
    int cantidad_huecos = list_size(memoria_sistema->lista_huecos);
    for(int i = 0; i < cantidad_huecos; i++)
    {
        hueco_t* hueco_actual = list_get(memoria_sistema->lista_huecos, i);
        log_debug(logger, "Hueco: %d, Base: %u, tamanio: %u", i, hueco_actual->base, hueco_actual->tamanio);
    }
}