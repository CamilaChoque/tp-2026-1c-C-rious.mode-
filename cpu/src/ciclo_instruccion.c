#include "../include/ciclo_instruccion.h"

void ejecutar_proceso()
{
    pthread_mutex_lock(&g_mx_pid_en_ejecucion);
    int pid = g_pid_en_ejecucion;
    pthread_mutex_unlock(&g_mx_pid_en_ejecucion);

    obtener_contexto_de_ejecucion(pid);

    // g_registros_cpu = contexto->registros;

    sem_wait(&sem_contexto);
    bool continuar_ejecutando = true;
    uint32_t pc;

    while (continuar_ejecutando)
    {
        // Fase Fetch: obtengo la proxima instruccion
        pc = g_registros_cpu->pc;
        fetch(pid, pc);

        sem_wait(&sem_instruccion_obtenida);

        // Fase Decode: Deserializo la instrucción en codigo de instruccion y parámetros.
        pthread_mutex_lock(&g_mx_instruccion_a_ejecutar);
        t_instruccion_deserializada *instruccion_a_ejecutar = decode(g_instruccion_a_ejecutar);
        free(g_instruccion_a_ejecutar);
        pthread_mutex_unlock(&g_mx_instruccion_a_ejecutar);

        // Fase Execute: Ejecuto la instrucción correspondiente y actualizo el PC
        t_paquete *paquete_syscall = execute(instruccion_a_ejecutar);

        // Fase Check Interrupt: Verifico interrupciones y actúo en consecuencia.
        if (paquete_syscall != NULL)
        {
            // Aumento PC y desalojo por syscall
            (g_registros_cpu->pc)++;
            guardar_contexto();
            enviar_paquete(paquete_syscall, socket_kernel_scheduler);
            eliminar_paquete(paquete_syscall);
            continuar_ejecutando = false;
            pthread_mutex_lock(&g_mx_pid_en_ejecucion);
            g_pid_en_ejecucion = -1;
            pthread_mutex_unlock(&g_mx_pid_en_ejecucion);
        }
        else
        {
            bool hay_interrupciones = chequear_interrupciones();
            continuar_ejecutando = !hay_interrupciones;
            if (!continuar_ejecutando)
            {
                desalojar_proceso();
                pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
                op_code oc_desalojo = g_respuesta_por_desalojo;
                pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
                if (oc_desalojo != HANDSHAKE_ERROR)
                {
                    t_paquete *respuesta_desalojo = crear_paquete(oc_desalojo);
                    respuesta_desalojo->buffer = crear_buffer(sizeof(uint32_t));
                    agregar_uint32_a_buffer(respuesta_desalojo->buffer, pid);
                    enviar_paquete(respuesta_desalojo, socket_kernel_scheduler);
                    eliminar_paquete(respuesta_desalojo);
                    pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
                    g_respuesta_por_desalojo = HANDSHAKE_ERROR;
                    pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
                    pthread_mutex_lock(&g_mx_logg);
                    log_debug(logger, "## (%d) Proceso desalojado por interrupcion: %d", pid, oc_desalojo);
                    pthread_mutex_unlock(&g_mx_logg);
                }
            }
        }

        string_array_destroy(instruccion_a_ejecutar->args);
        free(instruccion_a_ejecutar);
    }

    pthread_mutex_lock(&g_mx_estado_cpu);
    g_cpu_ocupada = false;
    pthread_mutex_unlock(&g_mx_estado_cpu);
    pthread_mutex_lock(&g_mx_interrupciones);
    g_interrupciones_pendientes = false;
    pthread_mutex_unlock(&g_mx_interrupciones);
}

void guardar_contexto()
{
    t_contexto *contexto = malloc(sizeof(t_contexto));
    t_paquete *paquete = crear_paquete(ACTUALIZAR_CONTEXTO);
    contexto->pid = g_pid_en_ejecucion;
    contexto->registros = g_registros_cpu;
    contexto->tabla_segmentos = g_contexto->tabla_segmentos;
    paquete->buffer = serializar_contexto(contexto);
    enviar_paquete(paquete, socket_kernel_memory);
    free(contexto);
    eliminar_paquete(paquete);
}

void fetch(uint32_t pid, uint32_t pc)
{
    // Aramo el buffer con el PID y el PC
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "## PID: %d - FETCH - Program Counter: %d", pid, pc);
    pthread_mutex_unlock(&g_mx_logg);
    t_paquete *paquete = crear_paquete(OBTENER_INSTRUCCION);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, pid);
    agregar_uint32_a_buffer(paquete->buffer, pc);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);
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
 * @return devuelve si la instruccion es syscall
 */
t_paquete *execute(t_instruccion_deserializada *instruccion_a_ejecutar)
{
    char *instruccion_log = string_duplicate(instruccion_a_ejecutar->args[0]);
    char *parametros_log;
    t_paquete *paquete = NULL;

    switch (instruccion_a_ejecutar->cod_instruccion)
    {
    case NOOP:
        paquete = ejecutar_noop();
        parametros_log = string_from_format("");
        break;
    case SET:
        paquete = ejecutar_set(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case MOV_IN:
        paquete = ejecutar_mov_in(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case MOV_OUT:
        paquete = ejecutar_mov_out(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case SUM:
        paquete = ejecutar_sum(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case SUB:
        paquete = ejecutar_sub(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case JNZ:
        paquete = ejecutar_jnz(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case COPY_MEM:
        paquete = ejecutar_copy_mem(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_CREATE:
        paquete = ejecutar_mutex_create(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_LOCK:
        paquete = ejecutar_mutex_lock(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MUTEX_UNLOCK:
        paquete = ejecutar_mutex_unlock(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case I_MEM_ALLOC:
        paquete = ejecutar_mem_alloc(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case I_MEM_FREE:
        paquete = ejecutar_mem_free(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case SLEEP:
        paquete = ejecutar_sleep(instruccion_a_ejecutar->args[1]);
        parametros_log = string_from_format("%s", instruccion_a_ejecutar->args[1]);
        break;
    case STDOUT:
        paquete = ejecutar_stdout(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case STDIN:
        paquete = ejecutar_stdin(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case INIT_PROC:
        paquete = ejecutar_init_proc(instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        parametros_log = string_from_format("%s %s", instruccion_a_ejecutar->args[1], instruccion_a_ejecutar->args[2]);
        break;
    case I_EXIT:
        paquete = ejecutar_exit();
        parametros_log = string_from_format("");
        break;
    default:
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "Instruccion desconocida");
        pthread_mutex_unlock(&g_mx_logg);
        break;
    }
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "## PID: %d - Ejecutando: %s - %s", g_pid_en_ejecucion, instruccion_log, parametros_log);
    pthread_mutex_unlock(&g_mx_logg);
    free(instruccion_log);
    free(parametros_log);
    return paquete;
}

bool chequear_interrupciones()
{
    bool hay_interrupciones = false;
    pthread_mutex_lock(&g_mx_interrupciones);
    hay_interrupciones = g_interrupciones_pendientes;
    if (hay_interrupciones)
    {
        pthread_mutex_lock(&g_mx_logg);
        log_info(logger, "## Interrupción recibida");
        pthread_mutex_unlock(&g_mx_logg);
        g_interrupciones_pendientes = false;
    }
    pthread_mutex_unlock(&g_mx_interrupciones);
    return hay_interrupciones;
}

void obtener_contexto_de_ejecucion(uint32_t pid)
{
    t_paquete *paquete = crear_paquete(OBTENER_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, pid);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);
}

void desalojar_proceso()
{
    guardar_contexto();
    pthread_mutex_lock(&g_mx_estado_cpu);
    g_cpu_ocupada = false;
    pthread_mutex_unlock(&g_mx_estado_cpu);
    g_pid_en_ejecucion = -1;
}