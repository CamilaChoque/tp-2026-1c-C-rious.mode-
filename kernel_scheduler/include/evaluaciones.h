#ifndef EVALUACIONES_H_
#define EVALUACIONES_H_

#include "../include/estructuras.h"

bool en_io_sleep(void* arg);
bool en_io_stdin(void* arg);
bool en_io_stdout(void* arg);
bool esta_disponible_cpu(void* arg);
bool esta_ocupada_cpu(void* arg);
bool esta_disponible_io(void* arg);
char* cod_op_a_string(op_code cod_op);

void* extraer_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
void* obtener_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
int obtener_indice(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
bool por_operacion_no_atendida(void* arg1, void* arg2);
bool por_mutex(void* arg1,void* arg2);
bool por_pid(void* arg1,void* arg2);
bool por_io(void* arg1, void* arg2);
bool por_cpu(void* arg1,void* arg2);
bool por_pid_en_cpu(void* arg1, void* arg2);
bool por_estado_en_cpu(void* arg1,void* arg2);
bool por_io_id(void* arg1, void* arg2);

t_list* filtrar_misma_prioridad(t_list* l_susp_ready, uint8_t prioridad);
void* el_de_mayor_prioridad(void* a, void* b);
bool es_mayor_prioridad(void* a, void* b);
bool no_fue_evaluado(void* arg);
void* max_time_suspension(void* a, void* b);

uint8_t obtener_prioridad_maxima(t_mutex *mutex_requerido);
bool cpu_ocupada_no_causante(void* arg);
bool es_causante_compactacion(void* arg);
void fin_por_bsod(void* arg);
void fin_por_programa(void* arg);
t_pcb* proc_prioridad_maxima(t_mutex *mutex_requerido);

void destruir_mutex_particular(void *arg);
void destruir_cpu_particular(void *arg);
void destruir_io_particular(void *arg);
void destruir_pcb(void* arg, char* motivo);
#endif