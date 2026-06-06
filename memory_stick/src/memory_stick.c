#include "../include/memory_stick.h"

void *g_memory;

pthread_mutex_t mx_memoria;

int main(int argc, char *argv[])
{
    signal(SIGINT, sign_handler);
    saludar("memory_stick");
    // Verificar que se hayan proporcionado los argumentos necesarios
    if (argc < 3)
    {
        error_show("Uso: %s <Archivo Config> <Tamaño>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Obtener la ruta del archivo de configuración desde los argumentos
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        error_show("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }

    // Obtengo config e incializo el log
    obtener_config(config_path);
    iniciar_log();

    // Obengo el tamaño y reservo memoria.
    int memory_stick_size = atoi(argv[2]);

    // Obtengo el tamaño y reservo memoria
    if (memory_stick_size <= 0)
    {
        log_error(logger, "No se proporcionó el tamaño de la memory stick");
        finalizar();
        return EXIT_FAILURE;
    }
    g_memory = malloc(memory_stick_size);

    // Conecto con el kernel memory
    conectar_kernel_memory();

    // Inicializo mutex
    pthread_mutex_init(&mx_memoria, NULL);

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
    }

    // Finalizo
    finalizar();
    return EXIT_SUCCESS;
}
