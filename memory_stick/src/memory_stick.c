#include "../include/memory_stick.h"

void *g_memory;

int main(int argc, char *argv[])
{
    signal(SIGINT, sign_handler);
    saludar("memory_stick");
    // Obengo el tamaño y reservo memoria.
    int memory_stick_size = atoi(argv[2])
    g_memory = malloc(memory_stick_size);
    
    // Obtengo config e incializo el log
    obtener_config(argv[1]);  
    iniciar_log();

    // Conecto con el kernel memory
    conectar_kernel_memory();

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
