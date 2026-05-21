#include "../include/ciclo_instruccion.h"

void ejecutar_proceso(void *args)
{
    uint32_t pid = (uint32_t)(uintptr_t)args;

    t_contexto *contexto = obtener_contexto_de_ejecucion(pid);

    g_registros_cpu = contexto->registros;

    bool continuar_ejecutando = true;
    uint32_t pc;
    char *instruccion;

    while (continuar_ejecutando)
    {
        // Fase Fetch: obtengo la proxima instruccion
        pc = g_registros_cpu->pc;
        instruccion = fetch(pid, pc);

        // Fase Decode: Deserializo la instrucción en codigo de instruccion y parámetros.
        t_instruccion_deserializada *instruccion_a_ejecutar = decode(instruccion);
        free(instruccion);

        // Fase Execute: Ejecuto la instrucción correspondiente y actualizo el PC
        execute(instruccion_a_ejecutar);

        // Fase Check Interrupt: Verifico interrupciones y actúo en consecuencia.
        continuar_ejecutando = chequear_interrupciones();

        if (!continuar_ejecutando)
        {
            guardar_contexto();
        }

        string_array_destroy(instruccion_a_ejecutar->args);
    }

    g_cpu_ocupada = false;
    pthread_mutex_lock(&g_mx_interrupciones);
    g_interrupciones_pendientes = false;
    pthread_mutex_unlock(&g_mx_interrupciones);
}

void guardar_contexto()
{
    t_contexto *contexto = malloc(sizeof(t_contexto));
    t_paquete *paquete = crear_paquete(ENVIAR_CONTEXTO);
    contexto->pid = g_pid_en_ejecucion;
    contexto->registros = g_registros_cpu;
    paquete->buffer = serializar_contexto(contexto);
    enviar_paquete(paquete, socket_kernel_memory);
    free(contexto);
    eliminar_paquete(paquete);
}

char *fetch(uint32_t pid, uint32_t pc)
{
    // Aramo el buffer con el PID y el PC
    t_paquete *paquete = crear_paquete(PROXIMA_INSTRUCCION);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, pid);
    agregar_uint32_a_buffer(paquete->buffer, pc);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    // Recibo la proxima instrucción
    op_code operacion = recibir_operacion(socket_kernel_memory);
    switch (operacion)
    {
    case HANDSHAKE_ERROR:
        log_error(logger, "Error al recibir la proxima instrucción");
        return NULL;
    case ENVIAR_CONTEXTO:
        uint32_t payload_size;
        recv(socket_kernel_memory, &payload_size, sizeof(uint32_t), MSG_WAITALL);
        t_buffer *buffer_instruccion = crear_buffer(payload_size);
        recv(socket_kernel_memory, buffer_instruccion->stream, payload_size, MSG_WAITALL);

        uint32_t len_instruccion = leer_uint32_de_buffer(buffer_instruccion);
        char *instruccion = leer_string_de_buffer(buffer_instruccion, &len_instruccion);
        liberar_buffer(buffer_instruccion);
        log_info(logger, "## PID: %i - FETCH - Program Counter: %i", pid, pc);
        return instruccion;
    default:
        log_error(logger, "Mensaje recibi del KM no reconocido");
        return NULL;
    }
}

/**
 * @brief Decodifica la instruccion y sus argumentos a partir de string
 * @param instruccion_string Instruccion a decodificar
 * @return La instrucción deserializada en código y argumentos.
 */
t_instruccion_deserializada *decode(char *instruccion_string)
{
    char **instruccion_decode = string_split(instruccion_string, " ");

    t_instruccion_deserializada *instruccion = malloc(sizeof(t_instruccion_deserializada));
    instruccion->cod_instruccion = obtener_instruccion_desde_string(instruccion_decode[0]);
    instruccion->args = instruccion_decode;
    return instruccion;
}

/**
 * @brief Fase de ejecucion de la instruccion obtenida
 * @param instruccion_a_ejecutar Instrucción deserializada en código de isntrucción y parámetros
 */
void execute(t_instruccion_deserializada *instruccion_a_ejecutar)
{
    char *instruccion_log = string_duplicate(instruccion_a_ejecutar->args[0]);
    char *parametros_log;

    switch (instruccion_a_ejecutar->cod_instruccion)
    {
    case NOOP:
        ejecutar_noop();
        parametros_log = string_from_format("");
        break;
    case SET:
        ejecutar_set(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case MOV_IN:
        ejecutar_mov_in(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case MOV_OUT:
        ejecutar_mov_out(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case SUM:
        ejecutar_sum(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case SUB:
        ejecutar_sub(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case JNZ:
        ejecutar_jnz(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case COPY_MEM:
        ejecutar_copy_mem(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_CREATE:
        ejecutar_mutex_create(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_LOCK:
        ejecutar_mutex_lock(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_UNLOCK:
        ejecutar_mutex_unlock(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MEM_ALLOC:
        ejecutar_mem_alloc(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case I_MEM_FREE:
        ejecutar_mem_free(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case SLEEP:
        ejecutar_sleep(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case STDOUT:
        ejecutar_stdout(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case STDIN:
        ejecutar_stdin(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case INIT_PROC:
        ejecutar_init_proc(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case I_EXIT:
        ejecutar_exit();
        parametros_log = string_from_format("");
        break;
    default:
        log_error(logger, "Instruccion desconocida");
        break;
    }
    log_info(logger, "## PID: %d - Ejecutando: %s - %s", g_pid_en_ejecucion, instruccion_log, parametros_log);
    free(instruccion_log);
    free(parametros_log);
}

bool chequear_interrupciones()
{
    bool hay_interrupciones = false;
    pthread_mutex_lock(&g_mx_interrupciones);
    hay_interrupciones = g_interrupciones_pendientes;
    if (hay_interrupciones)
    {
        log_info(logger, "##Interrupción recibida");
        g_interrupciones_pendientes = false;
    }
    pthread_mutex_unlock(&g_mx_interrupciones);
    return hay_interrupciones;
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