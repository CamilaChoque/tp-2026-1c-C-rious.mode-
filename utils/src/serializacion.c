#include "../include/serializacion.h"

/**
 * @brief Crea un nuevo buffer con el tamaño especificado.
 * @param size El tamaño del buffer a crear.
 * @return Un puntero al buffer creado.
 */
t_buffer *crear_buffer(uint32_t size)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));
    buffer->size = size;
    buffer->offset = 0;
    buffer->stream = malloc(size);
    return buffer;
}

/**
 * @brief Libera la memoria ocupada por un buffer.
 * @param buffer El buffer a liberar.
 */
void liberar_buffer(t_buffer *buffer)
{
    free(buffer->stream);
    free(buffer);
}

/**
 * @brief Agrega datos al buffer y avanza el offset.
 * @param buffer El buffer al que se agregarán los datos.
 * @param data Los datos a agregar.
 * @param size El tamaño de los datos a agregar.
 */
void agregar_a_buffer(t_buffer *buffer, void *data, uint32_t size)
{
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
}

/**
 * @brief Lee datos del buffer y avanza el offset.
 * @param buffer El buffer del que se leerán los datos.
 * @param data Los datos a leer.
 * @param size El tamaño de los datos a leer.
 */
void leer_buffer(t_buffer *buffer, void *data, uint32_t size)
{
    memcpy(data, buffer->stream + buffer->offset, size);
    buffer->offset += size;
}

/**
 * @brief Agrega un uint32_t al buffer y avanza el offset.
 * @param buffer El buffer al que se agregará el uint32_t.
 * @param data El uint32_t a agregar.
 */
void agregar_uint32_a_buffer(t_buffer *buffer, uint32_t data)
{
    agregar_a_buffer(buffer, &data, sizeof(uint32_t));
}

/**
 * @brief Lee un uint32_t del buffer y avanza el offset.
 * @param buffer El buffer del que se leerá el uint32_t.
 * @return El uint32_t leído del buffer.
 */
uint32_t leer_uint32_de_buffer(t_buffer *buffer)
{
    uint32_t data;
    leer_buffer(buffer, &data, sizeof(uint32_t));
    return data;
}

/**
 * @brief Agrega un uint8_t al buffer y avanza el offset.
 * @param buffer El buffer al que se agregará el uint8_t.
 * @param data El uint8_t a agregar.
 */
void agregar_uint8_a_buffer(t_buffer *buffer, uint8_t data)
{
    agregar_a_buffer(buffer, &data, sizeof(uint8_t));
}

/**
 * @brief Lee un uint8_t del buffer y avanza el offset.
 * @param buffer El buffer del que se leerá el uint8_t.
 * @return El uint8_t leído del buffer.
 */
uint8_t leer_uint8_de_buffer(t_buffer *buffer)
{
    uint8_t data;
    leer_buffer(buffer, &data, sizeof(uint8_t));
    return data;
}

/**
 * @brief Agrega una cadena de caracteres y su longitud al buffer y avanza el offset.
 * @param buffer El buffer al que se agregará la cadena de caracteres.
 * @param len La longitud de la cadena de caracteres.
 * @param string La cadena de caracteres a agregar.
 */
void agregar_string_a_buffer(t_buffer *buffer, uint32_t len, char *string)
{
    agregar_uint32_a_buffer(buffer, len);
    agregar_a_buffer(buffer, string, len);
}

/**
 * @brief Lee una cadena de caracteres y su longitud del buffer y avanza el offset.
 * @param buffer El buffer del que se leerá la cadena de caracteres.
 * @param len Un puntero a una variable donde se almacenará la longitud de la cadena de caracteres leída.
 * @return La cadena de caracteres leída del buffer.
 */
char *leer_string_de_buffer(t_buffer *buffer, uint32_t *len)
{
    *len = leer_uint32_de_buffer(buffer);
    char *string = malloc(*len + 1);
    leer_buffer(buffer, string, *len);
    string[*len] = '\0'; // Agrego el centinel de fin de cadena
    return string;
}