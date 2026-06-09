#include "../include/segmento.h"



/**
 * @brief Busca un hueco libre con espacio suficiente para alojar un segmento.
 * @param tamanio 
 * @return hueco_t* Puntero si existe uno adecuado, NULL Si no se encuentra.
 */

hueco_t* buscar_hueco_libre(uint32_t tamanio){
    int cantidad_huecos = list_size(memoria_sistema.lista_huecos);
    for(int i = 0; i < cantidad_huecos; i++)
    {
        hueco_t* hueco_actual = list_get(memoria_sistema.lista_huecos, i);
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
        int cantidad_huecos = list_size(memoria_sistema.lista_huecos);
        for(int i = 0; i < cantidad_huecos; i++)
        {
            if(list_get(memoria_sistema.lista_huecos, i) == hueco)
            {
                list_remove(memoria_sistema.lista_huecos, i);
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