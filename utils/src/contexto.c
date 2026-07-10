#include "../include/serializacion.h"
#include "../include/contexto.h"

/**
 * @brief Serializa el contexto de un proceso con PID al buffer
 * @param contexto Contexto de ejecutción
 * @return Buffer con el contexto serializado
 */
t_buffer *serializar_contexto(t_contexto *contexto)
{
    uint32_t size_buffer = sizeof(uint32_t) + sizeof(t_registros) + sizeof(uint32_t);
    bool is_empty = list_is_empty(contexto->tabla_segmentos->segmentos);

    uint32_t cantidad_segmentos = 0;
    if (!is_empty)
    {
        cantidad_segmentos = list_size(contexto->tabla_segmentos->segmentos);
    }

    size_buffer += cantidad_segmentos * (sizeof(uint32_t) * 3);
    t_buffer *buffer = crear_buffer(size_buffer);
    agregar_uint32_a_buffer(buffer, contexto->pid);
    agregar_uint32_a_buffer(buffer, contexto->registros->pc);
    agregar_uint8_a_buffer(buffer, contexto->registros->AX);
    agregar_uint8_a_buffer(buffer, contexto->registros->BX);
    agregar_uint8_a_buffer(buffer, contexto->registros->CX);
    agregar_uint8_a_buffer(buffer, contexto->registros->DX);
    agregar_uint32_a_buffer(buffer, contexto->registros->EAX);
    agregar_uint32_a_buffer(buffer, contexto->registros->EBX);
    agregar_uint32_a_buffer(buffer, contexto->registros->ECX);
    agregar_uint32_a_buffer(buffer, contexto->registros->EDX);
    agregar_uint32_a_buffer(buffer, contexto->registros->SI);
    agregar_uint32_a_buffer(buffer, contexto->registros->DI);
    agregar_uint32_a_buffer(buffer, cantidad_segmentos);

    for (int i = 0; i < cantidad_segmentos; i++)
    {
        t_segmento *segmento = list_get(contexto->tabla_segmentos->segmentos, i);
        agregar_uint32_a_buffer(buffer, segmento->id);
        agregar_uint32_a_buffer(buffer, segmento->base);
        agregar_uint32_a_buffer(buffer, segmento->limite);
    }
    return buffer;
}

/**
 * @brief Deserializa el contexto de un proceso desde el buffer
 * @param buffer Buffer con el contexto serializado
 * @return Contexto de ejecución
 */
t_contexto *deserializar_contexto(t_buffer *buffer)
{
    t_contexto *contexto = malloc(sizeof(t_contexto));
    contexto->registros = malloc(sizeof(t_registros));
    contexto->tabla_segmentos = malloc(sizeof(t_tabla_segmentos));
    contexto->tabla_segmentos->segmentos = list_create();
    contexto->pid = leer_uint32_de_buffer(buffer);
    contexto->registros->pc = leer_uint32_de_buffer(buffer);
    contexto->registros->AX = leer_uint8_de_buffer(buffer);
    contexto->registros->BX = leer_uint8_de_buffer(buffer);
    contexto->registros->CX = leer_uint8_de_buffer(buffer);
    contexto->registros->DX = leer_uint8_de_buffer(buffer);
    contexto->registros->EAX = leer_uint32_de_buffer(buffer);
    contexto->registros->EBX = leer_uint32_de_buffer(buffer);
    contexto->registros->ECX = leer_uint32_de_buffer(buffer);
    contexto->registros->EDX = leer_uint32_de_buffer(buffer);
    contexto->registros->SI = leer_uint32_de_buffer(buffer);
    contexto->registros->DI = leer_uint32_de_buffer(buffer);

    uint32_t cantidad_segmentos = leer_uint32_de_buffer(buffer);

    for (int i = 0; i < cantidad_segmentos; i++)
    {
        t_segmento *segmento = malloc(sizeof(t_segmento));
        segmento->id = leer_uint32_de_buffer(buffer);
        segmento->base = leer_uint32_de_buffer(buffer);
        segmento->limite = leer_uint32_de_buffer(buffer);
        list_add(contexto->tabla_segmentos->segmentos, segmento);
    }

    return contexto;
}

/**
 * @brief Libera los recursos del contexto
 * @param contexto contexto a eliminar
 */
void eliminar_contexto(t_contexto *contexto) 
{
    if (contexto == NULL) {
        return;
    }

    if (contexto->registros != NULL) {
        free(contexto->registros);
    }

    if (contexto->tabla_segmentos != NULL) 
    {
        if (contexto->tabla_segmentos->segmentos != NULL) {
            list_destroy_and_destroy_elements(contexto->tabla_segmentos->segmentos, free);
        }
        free(contexto->tabla_segmentos);
    }
    free(contexto);
}