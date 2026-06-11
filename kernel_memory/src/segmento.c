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
 * @brief genera un hueco nuevo con malloc
 * 
 * @param base 
 * @param tamanio 
 * @return hueco_t* 
 */
hueco_t* crear_hueco(uint32_t base, uint32_t tamanio){
    hueco_t* nuevo_hueco = malloc(sizeof(hueco_t));
    
    if (nuevo_hueco == NULL) return NULL;
    
    nuevo_hueco->base = base;
    nuevo_hueco->tamanio = tamanio;
    return nuevo_hueco;
}

/**
 * @brief destruye un hueco, aplicable a funciones de listas de las commons
 * 
 * @param hueco
 */
void destruir_hueco(void* hueco){
    hueco_t* hueco_auxiliar = (hueco_t*) hueco;
    free(hueco_auxiliar);
}

/**
 * @brief Crea e inicializa la estructura de un segmento
 * @param id_segmento 
 * @param base 
 * @param tamanio 
 * @return segmento_t* Puntero al segmento creado.
 */

segmento_t* crear_estructura_segmento(uint32_t id_segmento, uint32_t base, uint32_t tamanio)
{
    segmento_t* nuevo_segmento = malloc(sizeof(segmento_t));
    nuevo_segmento->id_segmento = id_segmento;
    nuevo_segmento->base = base;
    nuevo_segmento->tamanio = tamanio;
    //nuevo_segmento->limite = base + tamanio - 1;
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

