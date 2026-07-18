#include "../include/cpu.h"

uint8_t cpu_id;
int socket_kernel_scheduler;
int socket_kernel_memory;
t_list *lista_memory_sticks;
pthread_mutex_t g_mx_lista_memory_sticks;
t_config *config;
t_log *logger;
t_log_level log_level;
char *ip_kernel_scheduler;
char *puerto_kernel_scheduler;
char *ip_kernel_memory;
char *puerto_kernel_memory;

char *g_instruccion_a_ejecutar;

// Contexto de ejecución
bool g_cpu_ocupada;
t_contexto *g_contexto;
t_registros *g_registros_cpu;
uint32_t g_pid_en_ejecucion;
bool g_interrupciones_pendientes;
pthread_mutex_t g_mx_estado_cpu;
pthread_mutex_t g_mx_interrupciones;
pthread_mutex_t g_mx_instruccion_a_ejecutar;
pthread_mutex_t g_mx_pid_en_ejecucion;

// Diccionario de isntrucciones
t_dictionary *g_diccionario_instrucciones;
t_dictionary *g_diccionario_registros;

sem_t sem_contexto;
sem_t sem_instruccion_obtenida;

uint32_t g_tam_max_segmento;
pthread_mutex_t g_mx_tam_max_segmento;

sem_t sem_operacion_memoria;
void *g_buffer_consolidado_mmu;

op_code g_respuesta_por_desalojo;
sem_t g_sem_proceso_desalojado;
pthread_mutex_t g_mx_respuesta_por_desalojo;

pthread_mutex_t g_mx_logg;

int main(int argc, char *argv[])
{
    // Verificar que se hayan proporcionado los argumentos necesarios
    if (argc < 3)
    {
        error_show("Uso: %s <Archivo Config> <Identificador>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Obtener la ruta del archivo de configuración desde los argumentos
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        error_show("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }

    // Convertir el segundo argumento a un número entero para obtener el ID de la CPU
    cpu_id = atoi(argv[2]);
    if (cpu_id < 0)
    {
        error_show("El ID de la CPU debe ser un número entero positivo\n");
        return EXIT_FAILURE;
    }

    saludar("cpu");
    obtener_config(config_path);

    logger = log_create("cpu.log", "CPU", true, log_level);

    if (logger == NULL)
    {
        error_show("No se pudo loggear\n");
        exit(1);
    }

    log_debug(logger, "Logger iniciado");

    lista_memory_sticks = list_create();
    inicializar_diccionario_registros();
    inicializar_diccionario_instrucciones();

    pthread_mutex_init(&g_mx_lista_memory_sticks, NULL);
    pthread_mutex_init(&g_mx_estado_cpu, NULL);
    pthread_mutex_init(&g_mx_interrupciones, NULL);
    pthread_mutex_init(&g_mx_instruccion_a_ejecutar, NULL);
    pthread_mutex_init(&g_mx_pid_en_ejecucion, NULL);
    pthread_mutex_init(&g_mx_respuesta_por_desalojo, NULL);
    pthread_mutex_init(&g_mx_tam_max_segmento, NULL);
    pthread_mutex_init(&g_mx_logg, NULL);
    sem_init(&sem_contexto, 0, 0);
    sem_init(&sem_instruccion_obtenida, 0, 0);
    sem_init(&sem_operacion_memoria, 0, 0);
    sem_init(&g_sem_proceso_desalojado, 0, 0);

    g_respuesta_por_desalojo = HANDSHAKE_ERROR;

    g_cpu_ocupada = false;
    g_interrupciones_pendientes = false;
    g_tam_max_segmento = 128;

    // Me conecto al Kernel Scheduler y al Kernel Memory
    socket_kernel_scheduler = conectar_kernel_scheduler(cpu_id);
    socket_kernel_memory = conectar_kernel_memory(cpu_id);

    pthread_t thread_kernel_scheduler, thread_kernel_memory;

    pthread_create(&thread_kernel_memory, NULL, (void *)kernel_memory_handler, NULL);
    pthread_create(&thread_kernel_scheduler, NULL, (void *)kernel_scheduler_handler, NULL);
    pthread_join(thread_kernel_memory, NULL);
    pthread_join(thread_kernel_scheduler, NULL);

    log_debug(logger, "CPU lista");

    log_destroy(logger);
    config_destroy(config);

    pthread_mutex_destroy(&g_mx_lista_memory_sticks);
    pthread_mutex_destroy(&g_mx_estado_cpu);
    pthread_mutex_destroy(&g_mx_interrupciones);
    pthread_mutex_destroy(&g_mx_instruccion_a_ejecutar);
    pthread_mutex_destroy(&g_mx_pid_en_ejecucion);
    pthread_mutex_destroy(&g_mx_respuesta_por_desalojo);
    pthread_mutex_destroy(&g_mx_tam_max_segmento);
    pthread_mutex_destroy(&g_mx_logg);

    sem_destroy(&sem_contexto);
    sem_destroy(&sem_instruccion_obtenida);
    dictionary_destroy(g_diccionario_instrucciones);
    dictionary_destroy(g_diccionario_registros);
    return 0;
}
