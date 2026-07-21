#include "../include/syscalls.h"
#include "../include/mmu.h"

/**
 * @brief Solicitud de syscalls tipo mutex
 * @param nombre_mutex: nombre del mutex
 * @param codigo_syscall_mutex: código de syscall tipo mutex a solicitar
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *pedir_syscall_mutex(char *nombre_mutex, op_code codigo_syscall_mutex)
{
    uint32_t len = string_length(nombre_mutex);
    t_paquete *paquete = crear_paquete(codigo_syscall_mutex);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + len);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_string_a_buffer(paquete->buffer, len, nombre_mutex);
    return paquete;
}

/**
 * @brief Instruccion MUTEX_CREATE
 * @param nombre_mutex nombre del mutex a crear
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_mutex_create(char *nombre_mutex)
{
    t_paquete *paquete = pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_CREATE);
    return paquete;
}

/**
 * @brief Instruccion MUTEX_LOCK
 * @param nombre_mutex nombre del mutex a tomar
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_mutex_lock(char *nombre_mutex)
{
    t_paquete *paquete = pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_LOCK);
    return paquete;
}

/**
 * @brief Instruccion MUTEX_UNLOCK
 * @param nombre_mutex nombre del mutex a liberar
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_mutex_unlock(char *nombre_mutex)
{
    t_paquete *paquete = pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_UNLOCK);
    return paquete;
}

/**
 * @brief Instruccion MEM_ALLOC
 * @param id_segmento id del segmento a reservar
 * @param segmento_size tamaño del segmento
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_mem_alloc(char *id_segmento, char *segmento_size)
{
    uint32_t id = atoi(id_segmento);
    uint32_t size = atoi(segmento_size);
    t_paquete *paquete = crear_paquete(SYSCALL_MEM_ALLOC);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, id);
    agregar_uint32_a_buffer(paquete->buffer, size);
    return paquete;
}

/**
 * @brief Instruccion MEM_FREE
 * @param id_segmento id del segmento a liberar
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_mem_free(char *id_segmento)
{
    uint32_t id = atoi(id_segmento);
    t_paquete *paquete = crear_paquete(SYSCALL_MEM_FREE);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, id);
    return paquete;
}

/**
 * @brief Instruccion SLEEP
 * @param tiempo tiempo de IO tipo sleep
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_sleep(char *tiempo)
{
    uint32_t tiempo_sleep = atoi(tiempo);
    t_paquete *paquete = crear_paquete(SYSCALL_IO_SLEEP);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, tiempo_sleep);
    return paquete;
}

/**
 * @brief Solicitud de Syscall de tipo IO
 * @param registro_direccion_logica registro de direccion logica desde deonde solicitar IO
 * @param registro_size tamaño del registro a operar
 * @param codigo_syscall_io codigo de operacion de syscall de tipo IO
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *pedir_syscall_io(char *registro_direccion_logica, char *registro_size, op_code codigo_syscall_io)
{
    uint32_t reg_direccion_log = (uint32_t) obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_direccion_logica));
    uint32_t reg_size = (uint32_t) obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_size));

    int resultado_traduccion = mmu_traducir(reg_direccion_log, (size_t) reg_size);

    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger,"Inicio pedido de IO direccion física: %d, tamaño: %d",resultado_traduccion, reg_size);
    pthread_mutex_unlock(&g_mx_logg);
    
    if (resultado_traduccion == -1) 
    {
        // SEG FAULT detectado 
        t_paquete *paquete_seg_fault = crear_paquete(SEGMENTATION_FAULT);
        paquete_seg_fault->buffer = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(paquete_seg_fault->buffer, g_pid_en_ejecucion);
        return paquete_seg_fault;
    }

    uint32_t direccion_fisica = (uint32_t) resultado_traduccion;
    t_paquete *paquete = crear_paquete(codigo_syscall_io);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, direccion_fisica);
    agregar_uint32_a_buffer(paquete->buffer, reg_size);
    return paquete;
}

/**
 * @brief Instruccion STDOUT
 * @param registro_direccion_logica registro con direccion logica a leer.
 * @param registro_size tamaño a leer.
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_stdout(char *registro_direccion_logica, char *registro_size)
{
    t_paquete *paquete = pedir_syscall_io(registro_direccion_logica, registro_size, SYSCALL_IO_STDOUT);
    return paquete;
}

/**
 * @brief Instruccion STDIN
 * @param registro_direccion_logica registro con direccion logica donde guardar el contenido.
 * @param registro_size tamaño del dato a guardar.
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_stdin(char *registro_direccion_logica, char *registro_size)
{
    t_paquete *paquete = pedir_syscall_io(registro_direccion_logica, registro_size, SYSCALL_IO_STDIN);
    return paquete;
}

/**
 * @brief Instruccion INIT_PROC
 * @param archivo_instrucciones nombre del archivo de instrucciones
 * @param prioridad prioridad del proceso a crear
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_init_proc(char *archivo_instrucciones, char *prioridad)
{
    uint32_t len = string_length(archivo_instrucciones);
    uint8_t prio = atoi(prioridad);
    t_paquete *paquete = crear_paquete(SYSCALL_INIT_PROC);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + len + sizeof(uint8_t));
    log_debug(logger,"proceso que solicitó init_proc: %d" ,g_pid_en_ejecucion);
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    agregar_string_a_buffer(paquete->buffer, len, archivo_instrucciones);
    agregar_uint8_a_buffer(paquete->buffer, prio);
    return paquete;
}

/**
 * @brief Instruccion EXIT
 * @return t_paquete *paquete: paquete a enviar al KS
 */
t_paquete *ejecutar_exit()
{
    t_paquete *paquete = crear_paquete(SYSCALL_EXIT);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    return paquete;
}
