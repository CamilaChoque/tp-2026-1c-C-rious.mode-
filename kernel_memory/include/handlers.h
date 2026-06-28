#ifndef HANDLERS_H
#define HANDLERS_H

#include "kernel_memory.h"

// del KS handler
void atender_kernel_scheduler(int socket_kernel_scheduler);
void obtener_path_handler(int socket_cliente, t_buffer *buffer);
void enviar_op_code_mutex (int socket_cliente, op_code codigo, pthread_mutex_t mutex);
void enviar_op_code(int socket_cliente, op_code codigo);
void enviar_paquete_con_pid_mutex (int socket_cliente, op_code codigo, uint32_t pid, pthread_mutex_t mutex);
void enviar_paquete_con_pid (int socket_cliente, op_code codigo, uint32_t pid);
void finalizar_proceso_handler(int socket_kernel_scheduler, t_buffer *buffer, t_list *lista_procesos);
void stdin_handler(int socket_cliente, t_buffer *buffer_stdin);
void stdout_handler(int socket_cliente, t_buffer *buffer_stdout);
void suspender_proceso_handler(uint32_t pid);
void desuspender_proceso_handler(uint32_t pid);

// del CPU handler
void atender_cpu(int socket_cpu);
void obtener_contexto_handler(int socket_cliente, t_buffer *buffer, t_list *lista_procesos);
void enviar_instruccion_handler(int socket_cpu, t_buffer *buffer, t_list *lista_procesos);
void enviar_contexto(int socket_cpu, t_contexto *contexto);
void actualizar_contexto_handler(t_buffer *buffer, t_list *lista_procesos);
void* transformar_segmento_para_cpu (void* segmento_original);
t_list* crear_lista_segmentos_para_cpu (t_list* tabla_de_segmentos);
void liberar_contexto(t_contexto* contexto);
void actualizar_segmentos_con_contexto(t_list* lista_seg_cpu, t_pcb_memoria* pcb);

//del MS
memory_stick_t* obtener_stick_de_direccion (uint32_t dir_fisica);
void enviar_lectura_datos(int socket_cliente, uint32_t pid, uint32_t tamanio_lectura, uint32_t dir_base);
void* recibir_lectura_datos(int socket_cliente, uint32_t* bytes_leidos, uint32_t pid);
void lectura_memory_stick_individual(memory_stick_t* ms, uint32_t pid, uint32_t dir_fisica_interna, uint32_t tamanio, void* buffer);
void lectura_memory_stick_general(uint32_t pid, uint32_t direccion_fisica_inicial, uint32_t tamanio, void* buffer);
void lectura_memory_stick_general_mutex(uint32_t pid, uint32_t direccion_fisica_inicial, uint32_t tamanio, void* buffer);
void enviar_escritura_datos(int socket_cliente, uint32_t pid, uint32_t length_escritura, uint32_t dir_base, void* payload);
void escritura_memory_stick_individual (memory_stick_t* ms, uint32_t pid, uint32_t dir_fisica_interna, uint32_t tamanio, void* payload);
void escritura_memory_stick_general(uint32_t pid, uint32_t dir_fisica_inicial, uint32_t tamanio_total, void* payload_escritura);
void escritura_memory_stick_general_mutex(uint32_t pid, uint32_t dir_fisica_inicial, uint32_t tamanio_total, void* payload_escritura);
void ejecutar_bsod(void);
op_code recibir_operacion_y_validar(int socket_ms);

//del SWAP
void inicializar_swap(int socket_cliente, uint32_t tamanio_bloque, uint32_t tamanio_swap);
void eliminar_swap();
bool escribir_bloque_swap(uint32_t numero_bloque, uint32_t tamanio_datos, void* datos);
void enviar_segmento_a_swap(segmento_t* segmento, void *buffer);
bool leer_bloque_swap (uint32_t numero_bloque, uint32_t bytes_a_leer, void* buffer);
bool traer_segmento_de_swap (segmento_t* segmento);


#endif