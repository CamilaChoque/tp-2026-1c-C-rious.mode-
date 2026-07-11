#ifndef KERNEL_MEMORY_HANDLER_H_
#define KERNEL_MEMORY_HANDLER_H_

#include <commons/string.h>
#include <commons/collections/list.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/contexto.h"
#include "configuraciones.h"

extern t_registros *g_registros_cpu;
extern sem_t sem_contexto;
extern pthread_mutex_t g_mx_estado_cpu;
extern pthread_mutex_t g_mx_instruccion_a_ejecutar;
extern char *g_instruccion_a_ejecutar;
extern sem_t sem_instruccion_obtenida;
extern int socket_kernel_memory;

extern t_list *lista_memory_sticks;
extern pthread_mutex_t g_mx_lista_memory_sticks;

extern t_contexto *g_contexto;

extern uint32_t g_tam_max_segmento;
extern pthread_mutex_t g_mx_tam_max_segmento;
extern pthread_mutex_t g_mx_logg;

extern uint32_t g_pid_en_ejecucion;

/**
 * @brief Estructura del memory stick.
 */
typedef struct
{
    uint32_t memory_stick_id; /*!< ID del memory stick */
    int socket;               /*!< Socket de conexión con el memory stick */
    char *ip;                 /*!< IP del memory stick */
    char *puerto;             /*!< Puerto del memory stick */
    uint32_t tamaño;          /*!< Tamaño */
    uint32_t base_global;     /*!< Base Global en Memoria principal */
    pthread_mutex_t mx_stick; /*!< Mutex del stick */
    sem_t sem_respuesta;      /*!< Semaforo para sincronizar las respuestas de los sticks */
    void *buffer_destino;     /*!< Buffer enviado a los sticks */
    bool esta_activo;         /*!< Flag de memory stick activo */
} t_memory_stick;

void kernel_memory_handler(void);
void recibir_memory_stick(int socket_kernel_memory);
void ts_agregar_memory_stick(t_memory_stick *memory_stick, uint32_t index);
void ts_eliminar_memory_stick(t_memory_stick *memory_stick);
int ts_obtener_socket_memory_stick(uint32_t memory_stick_id);
void liberar_memory_stick(t_memory_stick *memory_stick);
t_memory_stick *ts_obtener_struct_memory_stick(uint32_t memory_stick_id);

#endif /* KERNEL_MEMORY_HANDLER_H_ */