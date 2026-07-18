#include "../include/kernel_memory.h"

//sockets
int socket_servidor;
int socket_kernel_scheduler = -1;

//config 
t_config *config;
char *puerto;
t_log_level log_level;
char *basepath = NULL; 
uint32_t tamanio_maximo_segmento;
char *estrategia_alojamiento;
int delay_instruccion;
int delay_compactacion;
//log
t_log *logger;
//semaforos
pthread_mutex_t mutex_procesos;
pthread_mutex_t mutex_cpus;
pthread_mutex_t mutex_envio_ks;
pthread_mutex_t mutex_socket_ks;
pthread_mutex_t mutex_swap_global;
//listas
t_list *lista_procesos;
t_list *lista_cpus;
//otros
memoria_t *memoria_sistema;
swap_t *swap;
bool compactacion_por_crear_segmento = false;
segmento_t* segmento_compactacion = NULL;

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        perror("Uso: <NombreArchivo> <Archivo Config>\n");
        return EXIT_FAILURE;
    }
    char *config_path = argv[1];
    if (config_path == NULL)
    {
        perror("No se proporcionó la ruta del archivo de configuración\n");
        return EXIT_FAILURE;
    }
    obtener_config(config_path);

    logger = iniciar_logger();
    if (logger == NULL)
    {
        perror("No se puede crear el logger");
        return EXIT_FAILURE;
    }

    lista_procesos = list_create();
    lista_cpus = list_create();

    pthread_mutex_init(&mutex_procesos, NULL);
    pthread_mutex_init(&mutex_cpus, NULL);
    pthread_mutex_init(&mutex_envio_ks, NULL);
    pthread_mutex_init(&mutex_socket_ks, NULL);
    pthread_mutex_init(&mutex_swap_global, NULL);

    memoria_sistema = inicializar_memoria_del_sistema(0);

    socket_servidor = iniciar_servidor(puerto);
    log_debug(logger, "Servidor listo para recibir cliente");
    esperar_clientes(socket_servidor, logger);


    config_destroy(config);
    log_destroy(logger);
    //Liberar estructuras
    return 0;
}

void esperar_clientes(int socket_servidor, t_log *logger)
{
    int id_hilo = 0;
    while (1)
    {
        int socket_cliente = esperar_conexion(socket_servidor);

        if (socket_cliente != -1)
        {
            pthread_t hilo_cliente; // crea un hilo generico

            int *socket_cliente_hilo = malloc(sizeof(int));
            if(socket_cliente_hilo==NULL){
                log_error(logger, "fallo el malloc en la creacion del socket del hilo");
                exit(EXIT_FAILURE);
            }
            *socket_cliente_hilo = socket_cliente;

            int result = pthread_create(&hilo_cliente, NULL, (void *)atender_cliente, socket_cliente_hilo);
            if(result != 0)
            {
                perror("Error creando hilo");
                free(socket_cliente_hilo);
                close(socket_cliente);
                continue;
            }
            pthread_detach(hilo_cliente); // manejamos a los hilos de forma independiente y que cuando terminen su trabajo se liberen sus recursos
            if (result != 0)
            {
                perror("Error creando hilo");
                return;
            }
            id_hilo++;
        }
    }
}
void *atender_cliente(void *arg)
{
    int socket_cliente = *(int *)arg;
    free(arg); // xq no lo usaremos mas
    op_code codigo_operacion = recibir_operacion(socket_cliente);
   
    switch (codigo_operacion)
    {
    case CPU:
    {
        t_buffer* buffer_cpu = obtener_buffer(socket_cliente);
        uint32_t cpuID = leer_uint32_de_buffer(buffer_cpu);
        liberar_buffer(buffer_cpu);
        cpu_t* cpu = inicializar_cpu(cpuID, socket_cliente);
        enviar_sticks_a_nueva_cpu(cpu);
        monitor_agregar_cpu_a_lista(cpu);
        log_info(logger, "## CPU %d Conectada", cpu->cpuID);
        atender_cpu(cpu);
        monitor_eliminar_cpu_de_lista(cpu);
        break;
    }
    case KERNEL_SCHEDULER:
    {
        enviar_op_code(socket_cliente, HANDSHAKE_OK);
        log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d\n", socket_cliente);
        pthread_mutex_lock(&mutex_socket_ks);
        socket_kernel_scheduler = socket_cliente;
        pthread_mutex_unlock(&mutex_socket_ks);
        atender_kernel_scheduler(socket_cliente);
        break;
    }
    case PLUG: //asi lo mandan desde ms
    {
        log_debug(logger, "Memory Stick conectado");
        t_buffer* buffer_memory_stick = obtener_buffer(socket_cliente);
        uint32_t longitud_ip;
        char* ip_ms = leer_string_de_buffer(buffer_memory_stick, &longitud_ip);
        uint32_t longitud_puerto;
        char* puerto_ms = leer_string_de_buffer(buffer_memory_stick, &longitud_puerto);
        uint32_t tamanio_ms = leer_uint32_de_buffer(buffer_memory_stick);
        log_debug(logger, "recv tamanio: %d",tamanio_ms); //a borrar
        liberar_buffer(buffer_memory_stick);

        memory_stick_t* ms = inicializar_memory_stick(tamanio_ms, socket_cliente, ip_ms, puerto_ms);
        free(ip_ms);
        free(puerto_ms);
        informar_plug_a_todas_las_cpus(ms);

        pthread_mutex_lock(&mutex_socket_ks);
        int socket_ks_seguro = socket_kernel_scheduler;
        pthread_mutex_unlock(&mutex_socket_ks);
        if(socket_ks_seguro != -1) {
            enviar_op_code_mutex(socket_ks_seguro, HAY_MEMORIA, mutex_envio_ks);
        }
        else log_debug(logger, "no se envia info al kernel scheduler, dado que no se conecto.");
        log_info(logger, "## Memory Stick de %d bytes Conectada", tamanio_ms);
        break;
    }
    case SWAP:
    {
        t_buffer* buffer_swap = obtener_buffer(socket_cliente);
        uint32_t tamanio_bloque = leer_uint32_de_buffer(buffer_swap);
        uint32_t tamanio_total_swap = leer_uint32_de_buffer(buffer_swap);
        liberar_buffer(buffer_swap);
        inicializar_swap(socket_cliente, tamanio_bloque, tamanio_total_swap);
        log_info(logger, "Swap Conectado");
        break;
    }
    case HANDSHAKE_ERROR:
    {
        log_error(logger, "Cliente desconectado");
        close(socket_cliente);
        return NULL;
    }
    default:
        log_error(logger, "Operacion desconocida");
        close(socket_cliente);
        return NULL;
    }

    return NULL;
}
t_log *iniciar_logger(void)
{
    t_log *nuevo_log;

    nuevo_log = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);
    // nuevo_log=log_create("kernel_memory.log","KERNEL_MEMORY",true,LOG_LEVEL_INFO);
    return nuevo_log;
}
t_config *obtener_config(char *config_path)
{
    config = config_create(config_path);

    if (config == NULL)
    {
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    puerto = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    basepath = config_get_string_value(config, "SCRIPTS_BASEPATH");
    delay_compactacion = config_get_int_value(config, "COMPACTION_DELAY");
    delay_instruccion = config_get_int_value(config, "INSTRUCTION_DELAY");
    tamanio_maximo_segmento = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    estrategia_alojamiento = config_get_string_value (config, "ALLOCATION_STRATEGY");

    printf("Config cargado correctamente.\n");

    return config;
}
