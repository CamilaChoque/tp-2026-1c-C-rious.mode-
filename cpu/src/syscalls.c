#include "../include/syscalls.h"

/**
 * @brief Solicitud de syscalls tipo mutex
 * @param nombre_mutex: nombre del mutex
 * @param codigo_syscall_mutex: código de syscall tipo mutex a solicitar
 */
void pedir_syscall_mutex(char *nombre_mutex, op_code codigo_syscall_mutex)
{
    uint32_t len = string_length(nombre_mutex);
    t_paquete *paquete = crear_paquete(codigo_syscall_mutex);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + len);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_string_a_buffer(paquete->buffer, len, nombre_mutex);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Instruccion MUTEX_CREATE
 * @param nombre_mutex nombre del mutex a crear
 */
void ejecutar_mutex_create(char *nombre_mutex)
{
    pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_CREATE);
}

/**
 * @brief Instruccion MUTEX_LOCK
 * @param nombre_mutex nombre del mutex a tomar
 */
void ejecutar_mutex_lock(char *nombre_mutex)
{
    pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_LOCK);
}

/**
 * @brief Instruccion MUTEX_UNLOCK
 * @param nombre_mutex nombre del mutex a liberar
 */
void ejecutar_mutex_unlock(char *nombre_mutex)
{
    pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_UNLOCK);
}

/**
 * @brief Instruccion MEM_ALLOC
 * @param id_segmento id del segmento a reservar
 * @param segmento_size tamaño del segmento
 */
void ejecutar_mem_alloc(char *id_segmento, char *segmento_size)
{
    uint32_t id = atoi(id_segmento);
    uint32_t size = atoi(segmento_size);
    t_paquete *paquete = crear_paquete(SYSCALL_MEM_ALLOC);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, id);
    agregar_uint32_a_buffer(paquete->buffer, size);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Instruccion MEM_FREE
 * @param id_segmento id del segmento a liberar
 */
void ejecutar_mem_free(char *id_segmento)
{
    uint32_t id = atoi(id_segmento);
    t_paquete *paquete = crear_paquete(SYSCALL_MEM_FREE);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, id);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Instruccion SLEEP
 * @param tiempo tiempo de IO tipo sleep
 */
void ejecutar_sleep(char *tiempo)
{
    uint32_t tiempo_sleep = atoi(tiempo);
    t_paquete *paquete = crear_paquete(SYSCALL_IO_SLEEP);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, tiempo_sleep);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Solicitud de Syscall de tipo IO
 * @param registro_direccion_logica registro de direccion logica desde deonde solicitar IO
 * @param registro_size tamaño del registro a operar
 * @param codigo_syscall_io codigo de operacion de syscall de tipo IO
 */
void pedir_syscall_io(char *registro_direccion_logica, char *registro_size, op_code codigo_syscall_io)
{
    uint32_t reg_direccion_log = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_direccion_logica));
    uint32_t reg_size =obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_size));
    t_paquete *paquete = crear_paquete(codigo_syscall_io);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, reg_direccion_log);
    agregar_uint32_a_buffer(paquete->buffer, reg_size);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Instruccion STDOUT
 * @param registro_direccion_logica registro con direccion logica a leer.
 * @param registro_size tamaño a leer.
 */
void ejecutar_stdout(char *registro_direccion_logica, char *registro_size)
{
    pedir_syscall_io(registro_direccion_logica, registro_size, SYSCALL_STDOUT);
}

/**
 * @brief Instruccion STDIN
 * @param registro_direccion_logica registro con direccion logica donde guardar el contenido.
 * @param registro_size tamaño del dato a guardar.
 */
void ejecutar_stdin(char *registro_direccion_logica, char *registro_size)
{
    pedir_syscall_io(registro_direccion_logica, registro_size, SYSCALL_STDIN);
}

/**
 * @brief Instruccion INIT_PROC
 * @param archivo_instrucciones nombre del archivo de instrucciones
 * @param prioridad prioridad del proceso a crear
 */
void ejecutar_init_proc(char *archivo_instrucciones, char *prioridad)
{
    uint32_t len = string_length(archivo_instrucciones);
    uint8_t prio = atoi(prioridad);
    t_paquete *paquete = crear_paquete(SYSCALL_INIT_PROC);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + len + sizeof(uint8_t));
    agregar_string_a_buffer(paquete->buffer, len, archivo_instrucciones);
    agregar_uint8_a_buffer(paquete->buffer, prio);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}

/**
 * @brief Instruccion EXIT
 */
void ejecutar_exit()
{
    t_paquete *paquete = crear_paquete(SYSCALL_EXIT);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    (g_registros_cpu->pc)++;
}
