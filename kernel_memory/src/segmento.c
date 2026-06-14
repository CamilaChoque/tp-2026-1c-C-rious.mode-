#include "../include/segmento.h"



/**
 * @brief Busca un hueco libre con espacio suficiente para alojar un segmento.
 * @param tamanio 
 * @return hueco_t* Puntero si existe uno adecuado, NULL Si no se encuentra.
 */

hueco_t* buscar_hueco_libre(uint32_t tamanio){
    int cantidad_huecos = list_size(memoria_sistema->lista_huecos);
    for(int i = 0; i < cantidad_huecos; i++)
    {
        hueco_t* hueco_actual = list_get(memoria_sistema->lista_huecos, i);
        if(hueco_actual->tamanio >= tamanio)
        {
            return hueco_actual;
        }
    }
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
    nuevo_segmento->id_segmento = id_segmento;
    nuevo_segmento->pid = pid;
    nuevo_segmento->base = base;
    nuevo_segmento->tamanio = tamanio;
    nuevo_segmento->esta_en_swap = false;
    nuevo_segmento->cantidad_bloques_swap = 0;
    nuevo_segmento->bloques_swap = NULL;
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

//Crear segmento 

void crear_segmento(int socket_kernel_scheduler, uint32_t pid, uint32_t id_segmento,uint32_t tamanio)
{
    //verifico si el tamaño que piden es mayor al que tengo en memoria
    if(tamanio > memoria_sistema->tamanio_total)
    {
        log_error(logger, "Segmento mayor al tamaño total de memoria");
        enviar_op_code(socket_kernel_scheduler, ERROR_MEMORIA_INSUFICIENTE);
        return;
    }
    //seccion critica, 
    pthread_mutex_lock(&memoria_sistema->mutex);

    //busco hueco disponible
    hueco_t* hueco_libre = buscar_hueco_libre(tamanio);
    if(hueco_libre != NULL)
    {
        uint32_t base_segmento = hueco_libre->base;
        reservar_hueco( hueco_libre, tamanio);
        t_pcb_memoria* proceso = buscar_en_lista_por_pid(lista_procesos, pid);
        if(proceso == NULL)
        {
            pthread_mutex_unlock(&memoria_sistema->mutex);
            log_error(logger, "PID %u inexistente", pid);
            return;
        }
        segmento_t* nuevo_segmento = crear_estructura_segmento(id_segmento, pid, base_segmento, tamanio);
        agregar_segmento_a_tabla(proceso,nuevo_segmento);
        agregar_segmento_lista_global(nuevo_segmento);
        actualizar_memoria_libre(tamanio);
        pthread_mutex_unlock(&memoria_sistema->mutex);
        log_info(logger, "## PID: %u - Segmento Creado %u - Tamaño: %u", pid, id_segmento, tamanio);
        enviar_op_code(socket_kernel_scheduler, SEGMENTO_CREADO);
        return;
    }
    // si no hay hueco disponible 


/* cuando hagas destruir segmento, mete esto, por si el array de bloques en swap hizo un malloc
if (seg->bloques_en_swap != NULL) {
        free(seg->bloques_swap);
    }
*/