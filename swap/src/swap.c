#include"../include/swap.h"

t_config* config;
t_log* logger;
t_log_level log_level;

char* puerto_swap;
int socket_kernel_memory;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* path_archivo;
int tamanio_archivo;
int tamanio_bloque;

FILE* swap;


int main(int argc, char* argv[]) {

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

    saludar("swap");
    obtener_config(config_path);
    logger = iniciar_log();

    socket_kernel_memory = conectar_con_km_handshake(ip_kernel_memory, puerto_kernel_memory);

    if (socket_kernel_memory < 0) {
        log_error(logger, "Abortando ejecución del módulo SWAP por fallo de conexión.");
        terminar_programa(socket_kernel_memory, logger, config);
        return EXIT_FAILURE;
    }

    inicializar_archivo();
    atender_operaciones();

    fclose(swap);
    terminar_programa(socket_kernel_memory, logger, config);
    return EXIT_SUCCESS;
}


void obtener_config(char *config_path){

    config = config_create(config_path);

    if (config == NULL)
    {
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    path_archivo = config_get_string_value(config, "SWAP_FILE_PATH");
    tamanio_archivo = config_get_int_value(config, "SWAP_FILE_SIZE");
    tamanio_bloque = config_get_int_value(config, "BLOCK_SIZE");
}

t_log* iniciar_log(){
    t_log* nuevo_log;
    nuevo_log=log_create("swap.log","SWAP",true,log_level);
    return nuevo_log;
}

/**
 * @brief Analiza si recibio bytes de la comunicacion, -1 si esta mal
 * 
 * @param bytes_recibidos 
 * @param respuesta 
 * @param logger 
 * @return int 
 */
int chequeo_respuesta_recv(ssize_t bytes_recibidos){
    if (bytes_recibidos <= 0){
        log_error(logger, "El Kernel memory no respondio o se desconecto");
        return -1;
    }
    log_info(logger, "recibi el mensaje");
    return 0;
}

/**
 * @brief hace el hanshake, -1 si da error, 1 si esta bien
 * 
 * @param socket_kernel_memory 
 * @param logger 
 * @return int 
 */
int handshake_con_kernel_memory(int socket_kernel_memory){ 
    t_paquete *paquete = crear_paquete(SWAP);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t) tamanio_bloque);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t) tamanio_archivo);    
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    op_code respuesta;
    ssize_t bytes_recibidos = recv(socket_kernel_memory, &respuesta, sizeof(op_code), MSG_WAITALL);
    if (chequeo_respuesta_recv(bytes_recibidos)==-1){
        return EXIT_FAILURE;
    }
    switch(respuesta){
        case HANDSHAKE_OK:
        log_info(logger, "¡Handshake exitoso!");
        return EXIT_SUCCESS;
        break;

        case HANDSHAKE_ERROR:
        log_error(logger, "El Kernel memory rechazó el Handshake.");
        return EXIT_FAILURE;
        break;

        default:
        log_error(logger, "Recibí un código inesperado");
        return EXIT_FAILURE;
    }
}

/**
 * @brief lleva a cabo la conexion con el servidory el handshake correspondiente
 * 
 * @param ip_kernel_memory 
 * @param puerto_kernel_memory 
 * @return int 
 */
int conectar_con_km_handshake(char* ip_kernel_memory, char* puerto_kernel_memory){

    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    
    if (socket_kernel_memory ==-1){
        log_error(logger, "No se pudo establecer la conexion con el Kernel Memory. Abortando...");
        return -1;
    }
    log_info(logger, "## Conectado a Kernel Memory");
    if(handshake_con_kernel_memory(socket_kernel_memory)==EXIT_FAILURE){
        return -1;
    }
    return socket_kernel_memory;
}

/**
 * @brief Hace fopen con path_archivo y modo wb+
 * 
 */
void inicializar_archivo(){
    swap = fopen(path_archivo, "wb+");
    if(swap==NULL){
        log_error(logger, "Ha ocurrido un error al abrir el archivo");
        exit(1);
    }
}

/**
 * @brief Realiza las operaciones de lectura y escritura con kernel memory
 * 
 */
void atender_operaciones(){
      while (1)
    {
        op_code codigo_operacion = recibir_operacion(socket_kernel_memory);
        switch (codigo_operacion)
        {
        case ESCRITURA_SWAP:
            t_buffer *buffer_escritura_swap = obtener_buffer(socket_kernel_memory);
            escritura_swap_handler(buffer_escritura_swap);
            liberar_buffer(buffer_escritura_swap);
            break;

        case LECTURA_SWAP:
            t_buffer *buffer_lectura_swap = obtener_buffer(socket_kernel_memory);
            lectura_swap_handler(buffer_lectura_swap);
            liberar_buffer(buffer_lectura_swap);
            break;

        case HANDSHAKE_ERROR:
            log_error(logger, "Se desconectó el Kernel Memory");
            return;

        default:
            log_error(logger, "Operacion desconocida del Kernel Memory");
            break;
        }
    }

}

/**
 * @brief realiza la escritura y el envio de confirmacion
 * 
 * @param buffer_escritura_swap 
 */
void escritura_swap_handler(t_buffer *buffer_escritura_swap){
    uint32_t numero_bloque_a_escribir = leer_uint32_de_buffer(buffer_escritura_swap);
    uint32_t tamanio_datos;
    char* datos = leer_string_de_buffer(buffer_escritura_swap, &tamanio_datos);

    //verifico que el tamaño de los datos sea menor al tamaño de bloque, si no trunco
    if(tamanio_datos > (uint32_t) tamanio_bloque) tamanio_datos = (uint32_t) tamanio_bloque;

    long desplazamiento = (long) numero_bloque_a_escribir * tamanio_bloque;
    fseek(swap, desplazamiento, SEEK_SET);
    fwrite(datos, 1, tamanio_datos, swap);

    log_info(logger, "## Escritura del bloque: %d", numero_bloque_a_escribir);

    op_code confirmacion = CONFIRMACION_ESCRITURA_SWAP;
    send(socket_kernel_memory, &confirmacion, sizeof(op_code), MSG_WAITALL);
    free(datos);
}

/**
 * @brief realiza la lectura y el envio de lo leido
 * 
 * @param buffer_lectura_swap 
 */
void lectura_swap_handler(t_buffer *buffer_lectura_swap){
    uint32_t numero_bloque_a_leer = leer_uint32_de_buffer(buffer_lectura_swap);

    char *bytes_leidos = malloc(tamanio_bloque);
    long desplazamiento = (long) numero_bloque_a_leer * tamanio_bloque;
    uint32_t tamanio_lectura = 0;
    fseek(swap, desplazamiento, SEEK_SET);
    tamanio_lectura = fread(bytes_leidos, 1, tamanio_bloque, swap);

    log_info(logger, "## Lectura del bloque: %d", numero_bloque_a_leer);

    t_paquete *paquete = crear_paquete(FINALIZACION_LECTURA_SWAP);
    paquete->buffer = crear_buffer(tamanio_lectura + sizeof(uint32_t));
    agregar_string_a_buffer(paquete->buffer, tamanio_lectura, bytes_leidos);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);
    free(bytes_leidos);
}