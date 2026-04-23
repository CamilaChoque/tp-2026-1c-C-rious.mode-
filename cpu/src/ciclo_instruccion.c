#include "../include/ciclo_instruccion.h"

void ejecutar_proceso(void *args)
{
    int pid = 1234;
    int program_counter = 5678;
    log_info(logger, "Ejecutando proceso con PID: %d y Program Counter: %d", pid, program_counter);
}

void desalojar_proceso(void *args)
{
    int pid = 1234;
    log_info(logger, "## Interrupción recibida");
    log_trace(logger, "Desalojando proceso con PID: %d", pid);
}

void fetch()
{
    log_info(logger, "## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>");
}

void decode()
{
    sleep(1000);
}

void execute()
{
    sleep(1000);
}

void chequear_interrupciones()
{
    if (g_interrupciones_pendientes)
    {
        log_info(logger, "##Interrupción recibida");
        // TODO guardar contexto y desalojar proceso
        g_interrupciones_pendientes = false;
    }
}