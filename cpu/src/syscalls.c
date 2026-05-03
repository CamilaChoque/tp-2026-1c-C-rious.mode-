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
    agregar_uint32_a_buffer(paquete->buffer, uint32_t g_pid_en_ejecucion);
    agregar_string_a_buffer(paquete->buffer, len, nombre_mutex);
    enviar_paquete(paquete, socket_kernel_scheduler);
    eliminar_paquete(paquete);
    g_registros_cpu->pc++;
}

/**
 * @brief Instruccion MUTEX_CREATE
 * @param nombre_mutex nombre del mutex a crear
 */
void ejecutar_mutex_create(char *nombre_mutex)
{
    pedir_syscall_mutex(nombre_mutex, SYSCALL_MUTEX_CREATE);
}