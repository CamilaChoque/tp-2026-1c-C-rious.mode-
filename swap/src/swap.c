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

int swap;
void* memoria_mapeada;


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
    inicializar_archivo();

    socket_kernel_memory = conectar_con_km_handshake(ip_kernel_memory, puerto_kernel_memory);

    if (socket_kernel_memory < 0) {
        log_error(logger, "Abortando ejecución del módulo SWAP por fallo de conexión.");
        msync(memoria_mapeada, tamanio_archivo, MS_SYNC);
        munmap(memoria_mapeada, tamanio_archivo);
        close(swap);
        terminar_programa(socket_kernel_memory, logger, config);
        return EXIT_FAILURE;
    }

    atender_operaciones();

    // fuerza el volcado a disco de cualquier página sucia remanente
    msync(memoria_mapeada, tamanio_archivo, MS_SYNC);
    // libera la tabla de páginas virtuales del proceso
    munmap(memoria_mapeada, tamanio_archivo);
    // cierra fd
    close(swap);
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
    log_debug(logger, "recibi el mensaje");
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
        log_debug(logger, "¡Handshake exitoso!");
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
 * @brief Hace open con path_archivo y permisos posix y lectura/escritura
 * 
 */
void inicializar_archivo(){
    //esto es mas a nivel syscalls de posix, en lugar del wrapper de la stdio.h
    // permisos de lectura/escritura, crear si no existe, 0666 determina los permisos POSIX del archivo.
    swap = open(path_archivo, O_RDWR | O_CREAT, 0666);
    if(swap==-1){
        log_error(logger, "Ha ocurrido un error al abrir el archivo");
        exit(1);
    }
    //Extender el archivo al tamaño requerido ANTES de mapearlo (Evita SIGBUS).
    if(ftruncate(swap, tamanio_archivo) == -1){
        log_error(logger, "Error al truncar el archivo SWAP al tamaño especificado");
        close(swap);
        exit(EXIT_FAILURE);
    }
    //Mapear el archivo físico a la Memoria Virtual del proceso.
    //null para que el SO elija la dir virtual, tamanio es la longitud del archivo, permite leer y escribir, permite modificaciones, el archivo, el desplazamiento inicial
    memoria_mapeada = mmap(NULL, tamanio_archivo, PROT_READ | PROT_WRITE, MAP_SHARED, swap, 0);
    
    //mmap, si falla, devuelve MAP_FAILED
    if(memoria_mapeada == MAP_FAILED){
        log_error(logger, "Error en Syscall mmap al intentar mapear el SWAP");
        close(swap);
        exit(EXIT_FAILURE);
    }
    
    log_debug(logger, "Archivo SWAP mapeado correctamente en memoria.");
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
    void* direccion_destino = (char*) memoria_mapeada + desplazamiento;

    // En lugar de fwrite, hace una copia en la Memoria Virtual
    memcpy(direccion_destino, datos, tamanio_datos);
    // MSYNC: Obliga a la MMU a marcar estas páginas como "sucias" y escribirlas al disco físico de inmediato.
    if (msync(direccion_destino, tamanio_datos, MS_SYNC) == -1) log_error(logger, "Fallo al sincronizar msync en escritura del bloque %d", numero_bloque_a_escribir);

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
    if (bytes_leidos == NULL) {
        log_error(logger, "Fallo de malloc en lectura_swap_handler");
        return;
    }

    long desplazamiento = (long) numero_bloque_a_leer * tamanio_bloque;
    void* direccion_origen = (char*) memoria_mapeada + desplazamiento;

    // En lugar de fread, copia desde la memoria mapeada al heap del proceso.
    memcpy(bytes_leidos, direccion_origen, tamanio_bloque);

    log_info(logger, "## Lectura del bloque: %d", numero_bloque_a_leer);

    t_paquete *paquete = crear_paquete(FINALIZACION_LECTURA_SWAP);
    paquete->buffer = crear_buffer(tamanio_bloque + sizeof(uint32_t));
    agregar_string_a_buffer(paquete->buffer, tamanio_bloque, bytes_leidos);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);
    free(bytes_leidos);
}