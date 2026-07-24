#include "../include/memory_stick.h"

void *g_memory;
t_configuraciones *configuraciones;
t_config *config;
t_log *logger;
int socket_kernel_memory;
uint32_t g_memory_size;
pthread_mutex_t mx_memoria;
int socket_server_memory_stick;
pthread_mutex_t g_mx_logg;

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
    g_memory_size = atoi(argv[2]);
    
    // Obtengo el tamaño y reservo memoria
    if (g_memory_size <= 0)
    {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "No se proporcionó el tamaño de la memory stick");
        pthread_mutex_unlock(&g_mx_logg);
        finalizar();
        return EXIT_FAILURE;
    }
    g_memory = calloc(1, g_memory_size);
    if (g_memory == NULL) {
        error_show("Error al hacer calloc de g_memory");
        exit(EXIT_FAILURE);
    }
    
    // Inicializo mutex
    pthread_mutex_init(&mx_memoria, NULL);

    // Conecto con el kernel memory
    conectar_kernel_memory();


    // Inicio servidor para esperara a los cpus
    iniciar_servidor_memory_stick();
    bool continuar_ejecutando = true;
    while (continuar_ejecutando)
    {
        // Espero multiples conexiones de CPUs y las atiendo en hilos separados
        pthread_t hilo_cpu;
        int socket_cpu = esperar_conexion(socket_server_memory_stick);

        if(socket_cpu < 0)
        {
            pthread_mutex_lock(&g_mx_logg);
            log_debug(logger, "Servidor Memory Stick: Deteniendo escucha por cierre de socket.");
            log_error(logger, "Kernel Memory finalizo la conexión por corrupcion (Blue Screen Of Death)");
            pthread_mutex_unlock(&g_mx_logg);
            
            break;
        }

        pthread_mutex_lock(&g_mx_logg);
        log_debug(logger, "CPU conectado con socket %d", socket_cpu);
        pthread_mutex_unlock(&g_mx_logg);
        int *socket_cpu_ptr = malloc(sizeof(int));
        *socket_cpu_ptr = socket_cpu;
        t_modulo *mod = malloc(sizeof(t_modulo));
        mod->modulo_atencion = M_CPU;
        mod->socket_atencion = socket_cpu_ptr;
        pthread_create(&hilo_cpu, NULL, (void *)atender_cliente, (void *)mod);
        pthread_detach(hilo_cpu);
    }

    // Finalizo
    finalizar();
    return EXIT_SUCCESS;
}
