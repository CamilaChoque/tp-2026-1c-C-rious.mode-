#include "../include/serializacion.h"
#include "../include/contexto.h"

/**
 * @brief Serializa el contexto de un proceso con PID al buffer
 * @param contexto Contexto de ejecutción
 * @return Buffer con el contexto serializado
 */
t_buffer *serializar_contexto(t_contexto *contexto)
{
    t_buffer *buffer = crear_buffer(sizeof(uint32_t) + sizeof(t_registros));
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
    leer_buffer(buffer, &contexto->pid, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->pc, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->AX, sizeof(uint8_t));
    leer_buffer(buffer, &contexto->registros->BX, sizeof(uint8_t));
    leer_buffer(buffer, &contexto->registros->CX, sizeof(uint8_t));
    leer_buffer(buffer, &contexto->registros->DX, sizeof(uint8_t));
    leer_buffer(buffer, &contexto->registros->EAX, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->EBX, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->ECX, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->EDX, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->SI, sizeof(uint32_t));
    leer_buffer(buffer, &contexto->registros->DI, sizeof(uint32_t));
    return contexto;
}