#include "../include/procesos.h"


pthread_mutex_t mutex_procesos;

//tengo que solucionar la entrega de la variable basepath, para no tener que mandarla siempre
/*void atender_recepcion_paquetes(int socket_cliente)
{
 t_paquete *paquete = llenar_paquete_para_deserializar(socket_cliente);

switch (paquete->codigo_operacion) {

    case OBTENER_PATH: {
        obtener_path_handler(socket_cliente, paquete->buffer, basepath, lista_procesos, logger);
        eliminar_paquete(paquete);
    break;    
    }
    case OBTENER_CONTEXTO: {
        obtener_contexto_handler(socket_cliente, paquete->buffer, lista_procesos);
        eliminar_paquete(paquete);
    break;
    }
    case HANDSHAKE_ERROR: {
    
    break;    
    }
    default: 
    break;
}
}*/
//se corrigio agregar concatenar que no lo estaba usando y se cerro el archivo antes ya que no era necesario esperar tanto para cerrarlo, (recuerda siempre que se termina de usar se debe cerrar)
//fijate que tenga añadido el string.h
t_list* obtener_lista_de_instrucciones (char* path_relativo, char* basepath)
{
    char* path_completo = concatenar_paths(path_relativo, basepath);
    FILE* archivo = validar_y_abrir_archivo(path_completo);
    if (archivo != NULL){
    t_list* lista_instrucciones = agregar_a_lista_con_archivo (archivo);
    fclose(archivo);
    free(path_completo);
    return lista_instrucciones;
    }
    else{
    free(path_completo);  
    return NULL;
    }
}


/**
 * @brief valida archivo con stat
 * 
 * @param path_completo 
 * @return FILE* te devuelve el archivo abierto o NULL
 */
FILE* validar_y_abrir_archivo(char *path_completo) {
    struct stat info_archivo;
    //comprueba existencia de la ruta
    if (stat(path_completo, &info_archivo) == -1) {
        perror("Error: La ruta no existe o es inválida");
        return NULL;
    }
    //comprueba si es un archivo
    if (!S_ISREG(info_archivo.st_mode)) {
        printf("Error: La ruta existe, pero no es un archivo (es un directorio u otro tipo).\n");
        return NULL;
    }
    //abre el archivo
    FILE *archivo = fopen(path_completo, "r");
    if (archivo == NULL) {
        perror("Error: El archivo es válido pero no hay permisos de lectura");
        return NULL;
    }
    return archivo;
}

/**
 * @brief agarra dos paths y los une
 * 
 * @param path_relativo primer path en orden
 * @param basepath segundo path
 * @return char* 
 */
char* concatenar_paths(char* path_relativo, char* basepath){
    size_t size_path_completo = strlen(basepath) + strlen(path_relativo) + 2;
//seria util hacer un chequeo si alguno de los dos es NULL
    char *path_completo = malloc(size_path_completo);
    if (path_completo == NULL) {
        perror("Error de memoria al crear la ruta");
        return NULL;
    }
    snprintf(path_completo, size_path_completo, "%s/%s", basepath, path_relativo);
    return path_completo;
}

/**
 * @brief arma una lista con lineas sacadas de un archivo de texto
 * 
 * @param archivo el archivo, que debe estar abierto
 * @return t_list* lista completa
 */
t_list* agregar_a_lista_con_archivo (FILE *archivo){
    int MAX_LONGITUD_LINEA = 256;
    char buffer_linea [MAX_LONGITUD_LINEA];
    t_list* lista_instrucciones = list_create();

    //fgets lee el archivo hasta un /n, devuelve NULL cuando termina de leer el archivo
    while (fgets(buffer_linea, sizeof(buffer_linea), archivo) != NULL) {
        //strcspn lee el buffer_linea hasta que encuentra el /n, el = /0 hace que lo pise
        buffer_linea[ strcspn(buffer_linea, "\n") ] = '\0';

        //podria hacer un if por si la instruccion que leyo esta vacia

        //hace el duplicate para que no se pisen los punteros al iterar el while
        char *linea_para_lista = strdup(buffer_linea);
        list_add(lista_instrucciones, linea_para_lista);
    }
    return lista_instrucciones;    
}

/**
 * @brief hace el trabajo relacionado al op_code del nombre
 * 
 * @param socket_cliente con quien se comunica
 * @param buffer del paquete a deserializar
 * @param basepath variable global
 * @param lista_de_procesos variable global
 * @param logger variable global
 */
void obtener_path_handler (int socket_cliente, t_buffer *buffer, char* basepath, t_list* lista_de_procesos, t_log* logger){
    uint32_t len_path;
    char* path = leer_string_de_buffer(buffer, &len_path);
    uint32_t pid = leer_uint32_de_buffer(buffer);
    t_pcb_memoria* procesoNuevo = crear_proceso (pid, path, basepath, logger);
    //seccion critica 
    pthread_mutex_lock(&mutex_procesos);
    list_add (lista_de_procesos, procesoNuevo);
    pthread_mutex_unlock(&mutex_procesos);
    //estaria bueno hacer un chequeo de las cosas
    enviar_op_code(socket_cliente, HANDSHAKE_OK);
    free(path);
}

void obtener_contexto_handler (int socket_cliente, t_buffer *buffer, t_list* lista_de_procesos){
    uint32_t pid = leer_uint32_de_buffer(buffer); 
    log_info(logger, "CPU pidió contexto");
    t_pcb_memoria* auxiliar = buscar_en_lista_por_pid (lista_de_procesos, pid);
    if(auxiliar == NULL){
        log_error(logger, "PID no encontrado");
        return;
    }
    t_contexto* contexto = armar_contexto_con_pcb(auxiliar);
    enviar_contexto(socket_cliente, contexto);
    free(contexto);
}




void enviar_instruccion_handler(int socket_cpu, t_buffer* buffer, t_list* lista_de_procesos){
    uint32_t pid = leer_uint32_de_buffer(buffer);
    pthread_mutex_lock(&mutex_procesos);
    t_pcb_memoria* pcb = buscar_en_lista_por_pid(lista_de_procesos, pid);
    if (pcb == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PID no encontrado");
        return;
    }
    uint32_t pc = pcb->registros.pc;
    if (pc >= list_size(pcb->instrucciones))
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger, "PC fuera de rango - PID: %d", pid);
        return;
    }
    char* instruccion = list_get(pcb->instrucciones, pc);
    pthread_mutex_unlock(&mutex_procesos);
    log_info(logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
    uint32_t len = strlen(instruccion);
    t_buffer* buffer_envio = crear_buffer(sizeof(uint32_t) + len);
    agregar_string_a_buffer(buffer_envio, len, instruccion);
    t_paquete* paquete = crear_paquete(ENVIAR_INSTRUCCION);
    paquete->buffer = buffer_envio;
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}
