#ifndef MMU_H_
#define MMU_H_

#include <math.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"
#include "../../utils/include/serializacion.h"
#include "kernel_memory_handler.h"

extern uint32_t g_tam_max_segmento;
extern t_contexto *g_contexto;
extern t_list *lista_memory_sticks;
extern pthread_mutex_t g_mx_lista_memory_sticks;
extern sem_t sem_operacion_memoria;
extern void *g_buffer_consolidado_mmu;
extern uint32_t g_pid_en_ejecucion;
extern pthread_mutex_t g_mx_logg;

typedef struct
{
    uint32_t memory_stick_id;
    uint32_t direccion_fisica_global;
    uint32_t tamaño_a_operar;
    uint32_t offset_en_buffer_origen;
} t_sub_peticion;

// Tipo de operacion en memoria
typedef enum
{
    MMU_LEER,
    MMU_ESCRIBIR
} t_mmu_op;

// Estructura de argumentos para el pthread_create
typedef struct
{
    t_sub_peticion *sub_peticion;
    t_mmu_op operacion;
    void *buffer_datos_total;
    t_memory_stick *stick_asociado;
} t_hilo_mmu_arg;

int mmu_traducir(uint32_t direccion_logica, size_t tam_a_operar);
int obtener_direccion_fisica(int num_segmento, int desplazamiento);
t_list *dividir_solicitudes_a_sticks(size_t tamaño_total, uint32_t num_segmento, uint32_t desplazamiento);
t_segmento *buscar_segmento_en_tabla(t_list *tabla, uint32_t num_segmento);
void ejecutar_sub_peticion_mmu(t_sub_peticion *sub, t_mmu_op operacion, void *buffer_datos_total);
void enviar_solicitudes_a_sticks(t_list *lista_sub_peticiones, t_mmu_op operacion, void *buffer_datos_total);

#endif /* MMU_H_ */
