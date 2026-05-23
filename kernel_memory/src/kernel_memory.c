#include "../include/kernel_memory.h"

int socket_servidor;
int socket_cpu;
int socket_memory_stick;
int socket_kernel_scheduler;
int socket_swap;
char *puerto;
t_config *config;
t_log *logger;
t_log_level log_level;
char *basepath = NULL; // este es el directorio
pthread_mutex_t mutex_procesos;
t_list *lista_procesos;
pthread_mutex_t mutex_cpus;
t_list *lista_cpus;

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

    socket_servidor = iniciar_servidor(puerto);
    log_info(logger, "Servidor listo para recibir cliente");

    esperar_clientes(socket_servidor, logger);

    // destruir logger y config - no lo pondre aqui xq no saldra mas de esperar_clientes
    // config_destroy(config);
    // log_destroy(logger);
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

            int *socket_cliente_hilo = malloc(sizeof(int)); // YSAAC: aca no seria mejor una variable tipo socket en vez del int? para no llamar a una variable mas grande de lo que siempre tendras
            *socket_cliente_hilo = socket_cliente;

            int result = pthread_create(&hilo_cliente, NULL, (void *)atender_cliente, socket_cliente_hilo);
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
    /*t_paquete *paquete = llenar_paquete_para_deserializar(socket_cliente);

        if (paquete == NULL){
            log_error(logger, "Cliente desconectado");
            close(socket_cliente);
            return NULL;
        }*/

    switch (/*paquete->*/ codigo_operacion)
    {
    case CPU:
        log_info(logger, "CPU Conectada");
        /*uint32_t cpuID = leer_uint32_de_buffer(paquete->buffer);
        eliminar_paquete(paquete);*/
        uint32_t size_payload;
        recv(socket_cliente, &size_payload, sizeof(uint32_t), MSG_WAITALL);
        uint32_t cpuID;
        recv(socket_cliente, &cpuID, sizeof(uint32_t), MSG_WAITALL);
        monitor_agregar_cpu_a_lista(cpuID);
        enviar_op_code(socket_cliente, HANDSHAKE_OK);
        log_info(logger, "se recibio una cpu con CPU ID %d", cpuID);
        atender_cpu(socket_cliente);
        monitor_eliminar_cpu_de_lista(cpuID);
        break;

    case KERNEL_SCHEDULER:
        log_info(logger, "Kernel Scheduler Conectado");
        // eliminar_paquete(paquete);
        enviar_op_code(socket_cliente, HANDSHAKE_OK);
        atender_kernel_scheduler(socket_cliente);
        break;

    case MEMORY_STICK:
        log_info(logger, "Memory Stick conectado");
        // eliminar_paquete(paquete);
        //  atender_memory_stick(socket_cliente);
        break;

    case SWAP:
        log_info(logger, "Swap conectado");
        // eliminar_paquete(paquete);
        break;

    case HANDSHAKE_ERROR:
        log_error(logger, "Cliente desconectado");
        // eliminar_paquete(paquete);
        close(socket_cliente);
        return NULL;

    default:
        log_error(logger, "Operacion desconocida");
        // eliminar_paquete(paquete);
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

    printf("Config cargado correctamente.\n");

    return config;
}

/*comunicacion-monohilo*/
/*socket_cpu=esperar_conexion(socket_servidor,logger);
log_info(logger,"## CPU <ID> Conectada");
socket_memory_stick=esperar_conexion(socket_servidor,logger);
log_info(logger,"## Memory Stick de <TAMANIO> Conectada");
socket_kernel_scheduler=esperar_conexion(socket_servidor,logger);
log_info(logger,"## Kernel Scheduler Conectado - FD del socket: <FD_DEL_SOCKET>");
socket_swap=esperar_conexion(socket_servidor,logger);
log_info(logger,"## Swap Conectada");*/

// Es el codigo de Cami, no tocar, solo lo movi para ver mejor lo de arriba.