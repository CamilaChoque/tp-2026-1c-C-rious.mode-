#include <../include/config_kernel_scheduler.h>

t_config *config;
t_log * logger;
t_log_level log_level;

char* puerto_kernel_scheduler;
char* ip_kernel_memory;
char* puerto_kernel_memory;
int socket_kernel_memory;
int socket_servidor;

t_config* obtener_config(){
    config = config_create("kernel_scheduler.config");

    if (config == NULL ){
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    puerto_kernel_scheduler = config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

    printf("Config cargado correctamente.\n");
    return config;
}

t_log* iniciar_logger(void){
    t_log* nuevo_log;

    nuevo_log = log_create("./kernel.log","KERNEL",true,log_level);

    if(nuevo_log == NULL){
        printf("ERROR creando logger.\n");
        exit(EXIT_FAILURE);
    }

    printf("Logger conectado correctamente.\n");

    return nuevo_log;
}

int handshake_kernel_memory(t_log *logger, char *ip, char *puerto_kernel_memory){ // Probablemente en un futuro sea mejor usar un puerto local, ahora uso un puerto global porque el handshake es especifico para el kernel_memory.

    socket_kernel_memory = crear_conexion(ip, puerto_kernel_memory);
    if (socket_kernel_memory == -1)
    {
        log_error(logger, "No se pudo conectar con el kernel memory");
        exit(EXIT_FAILURE);
    }

    op_code presentacion = KERNEL_SCHEDULER;
    send(socket_kernel_memory, &presentacion, sizeof(op_code), 0);

    op_code respuesta;
    ssize_t bytes_recibidos = recv(socket_kernel_memory,&respuesta,sizeof(op_code), MSG_WAITALL);
    if (bytes_recibidos <= 0){
        log_error(logger, "Kernel Memory no respondio o se desconecto.");
        return -1; //Es mejor EXIT FAILURE? buscar luego cual es mejor en este caso.
    }

    if (respuesta == HANDSHAKE_OK){
        log_info(logger, "Conectado con Kernel Memory");
        return socket_kernel_memory;
    }
    else if (respuesta == HANDSHAKE_ERROR){
        log_error(logger,"Kernel Memory rechazo la conexion.");
        return -1;
    }
    else{
        log_error(logger, "Respuesta inesperada en handshake");
        return -1;
    }
}

void inicializar(){
    obtener_config();
    logger = iniciar_logger();
    if(logger == NULL){
        perror("No se puede crear el logger");
        exit(EXIT_FAILURE);
    }
    socket_kernel_memory = handshake_kernel_memory(logger, ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1){
        exit(EXIT_FAILURE);
    }
    socket_servidor = iniciar_servidor(puerto_kernel_scheduler);
    log_info(logger, "Servidor listo para recibir clientes");    
}

// Deberia unificar el manejo de errores, a veces finaliza con un return y en otras con un