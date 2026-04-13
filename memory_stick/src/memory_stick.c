#include "../include/memory_stick.h"

int main(int argc, char **argv[])
{
    signal(SIGINT, sign_handler);
    saludar("memory_stick");
    // Obtengo config e incializo el log
    obtener_config();
    iniciar_log();

    // Conecto con el kernel memory
    conectar_kernel_memory(argv[0]);

    // Inicio servidor para esperara a los cpus
    iniciar_servidor_memory_stick();
    while (1)
    {
        // Espero multiples conexiones de CPUs y las atiendo en hilos separados
        pthread_t hilo_cpu;
        int socket_cpu = esperar_conexion(socket_server_memory_stick);
        log_info(logger, "CPU conectado con socket %d", socket_cpu);
        int *socket_cpu_ptr = malloc(sizeof(int));
        *socket_cpu_ptr = socket_cpu;
        pthread_create(&hilo_cpu, NULL, (void *)atender_cpu, socket_cpu_ptr);
        pthread_detach(hilo_cpu);
        free(socket_cpu_ptr);
    }

    // Finalizo
    finalizar();
    return 0;
}
