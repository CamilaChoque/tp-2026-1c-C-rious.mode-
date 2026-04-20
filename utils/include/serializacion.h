#ifndef SERIALIZACION_H_
#define SERIALIZACION_H_

#include "utils.h"

t_buffer *crear_buffer(uint32_t size);
void liberar_buffer(t_buffer *buffer);
void agregar_a_buffer(t_buffer *buffer, void *data, uint32_t size);
void leer_buffer(t_buffer *buffer, void *data, uint32_t size);
void agregar_uint32_a_buffer(t_buffer *buffer, uint32_t data);
uint32_t leer_uint32_de_buffer(t_buffer *buffer);
void agregar_uint8_a_buffer(t_buffer *buffer, uint8_t data);
uint8_t leer_uint8_de_buffer(t_buffer *buffer);
void agregar_string_a_buffer(t_buffer *buffer, uint32_t len, char *string);
char *leer_string_de_buffer(t_buffer *buffer, uint32_t *len);

#endif /* SERIALIZACION_H_ */