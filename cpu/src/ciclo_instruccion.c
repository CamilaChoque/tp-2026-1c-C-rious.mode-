#include "../include/ciclo_instruccion.h"

void ejecutar_proceso(void *args)
{
    uint32_t pid = (uint32_t)(uintptr_t)args;

    t_contexto *contexto = obtener_contexto_de_ejecucion(pid);

    t_registros registros = *(contexto->registros);

    free(contexto->registros);
    free(contexto);

    uint32_t pc = registros.pc;

    bool continuar_ejecutando = true;
    char *instruccion;

    while (continuar_ejecutando)
    {
        log_info(logger, "Ejecutando proceso con PID: %d y Program Counter: %d", pid, pc);
        instruccion = fetch(pid, pc);
        decode();
        execute();
        chequear_interrupciones();
        break; // TODO eliminar este break para que el proceso siga ejecutándose
    }

    free(instruccion);
}

void desalojar_proceso(void *args)
{
    int pid = 1234;
    log_info(logger, "## Interrupción recibida");
    log_trace(logger, "Desalojando proceso con PID: %d", pid);
}

char *fetch(uint32_t pid, uint32_t pc)
{
    char *instruccion = string_new();
    // TODO obtener instrucción de kernel memory
    return instruccion;
}

void decode()
{
    // TODO decodificar instrucción y parámetros
    sleep(1000);
}

void execute()
{
    // TODO ejecutar instrucción decodificada
    sleep(1000);
}

void chequear_interrupciones()
{
    bool hay_interrupciones = false;
    // TODO verificar si hay interrupciones pendientes
    pthread_mutex_lock(&g_mx_interrupciones);
    hay_interrupciones = g_interrupciones_pendientes;
    if (hay_interrupciones)
    {
        log_info(logger, "##Interrupción recibida");
        // TODO guardar contexto y desalojar proceso
        g_interrupciones_pendientes = false;
    }
    pthread_mutex_unlock(&g_mx_interrupciones);
}

t_contexto *obtener_contexto_de_ejecucion(uint32_t pid)
{
    t_paquete *paquete = crear_paquete(OBTENER_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, pid);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    op_code operacion = recibir_operacion(socket_kernel_memory);
    if (operacion != HANDSHAKE_ERROR)
    {
        log_error(logger, "Error al obtener contexto de ejecución");
        return NULL;
    }

    uint32_t size;
    recv(socket_kernel_memory, &size, sizeof(uint32_t), MSG_WAITALL);
    t_buffer *buffer_contexto = crear_buffer(size);
    recv(socket_kernel_memory, buffer_contexto->stream, size, MSG_WAITALL);
    t_contexto *contexto = deserializar_contexto(buffer_contexto);
    liberar_buffer(buffer_contexto);
    return contexto;
}