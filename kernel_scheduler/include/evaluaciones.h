#ifndef EVALUACIONES_H_
#define EVALUACIONES_H_

#include "../../utils/include/utils.h"
#include "estructuras.h"
#include "config_kernel_scheduler.h" 

bool en_io_sleep(void* arg);
bool en_io_stdin(void* arg);
bool en_io_stdout(void* arg);
bool esta_disponible_cpu(void* arg);
bool esta_disponible_io(void* arg);
char* cod_op_a_string(op_code cod_op);

void* extraer_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
void* obtener_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
int obtener_indice(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
bool por_operacion(void* arg1,void* arg2);
bool por_mutex(void* arg1,void* arg2);
bool por_pid(void* arg1,void* arg2);
bool por_io(void* arg1, void* arg2);
bool por_cpu(void* arg1,void* arg2);
bool por_pid_en_cpu(void* arg1, void* arg2);
bool por_estado_en_cpu(void* arg1,void* arg2);
bool por_io_id(void* arg1, void* arg2);

t_list* filtrar_misma_prioridad(t_list* l_susp_ready, int prioridad);
void* mayor_prioridad(void* a, void* b);
bool no_fue_evaluado(void* arg);
void* min_time_suspension(void* a, void* b);
uint8_t obtener_prioridad_maxima(t_mutex *mutex_requerido);
bool esta_ocupada_cpu(void* arg);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void finalizar_proceso_por_bsod(void* arg);
uint8_t obtener_prioridad_maxima(t_mutex *mutex_requerido);
void evaluar_el_siguiente_desuspendido();

#endif