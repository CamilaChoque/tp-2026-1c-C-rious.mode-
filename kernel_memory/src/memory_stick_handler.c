#include "../include/handlers.h"


/**
 * @brief devuelve el ms de la lista que tiene esa direccion fisica
 * 
 * @param dir_fisica 
 * @return memory_stick_t* 
 */
memory_stick_t* obtener_stick_de_direccion (uint32_t dir_fisica){
    for(int i = 0; i < list_size(memoria_sistema->lista_memory_sticks); i++) {
        memory_stick_t* ms = list_get(memoria_sistema->lista_memory_sticks, i);
        if(dir_fisica >= ms->base && dir_fisica < (ms->base + ms->tamanio)) {
            return ms;
        }
    }
    return NULL;
}
void leer_memory_stick_generico(uint32_t base, uint32_t tamanio, void* buffer){

}

void leer_memory_stick_privado (memory_stick_t* ms, uint32_t offset_interno, uint32_t size, void* buffer){

}

