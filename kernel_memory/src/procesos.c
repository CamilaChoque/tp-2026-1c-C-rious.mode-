#include "procesos.h"
#include "globales_kernel_memory.h"

//tengo que solucionar la entrega de la variable basepath, para no tener que mandarla siempre
void atender_recepcion_paquetes(int socket_cliente)
{
 t_paquete *paquete = llenar_paquete_para_deserializar(socket_cliente);

switch (paquete->codigo_operacion) {

    case OBTENER_PATH: {
        obtener_path_handler(paquete->buffer, basepath);
        eliminar_paquete(paquete);
    break;    
    }
    case OBTENER_CONTEXTO: {
        obtener_contexto_handler(paquete->buffer);
        eliminar_paquete(paquete);
    break;
    }
    case HANDSHAKE_ERROR: {
    
    break;    
    }
    default: 
    break;
}
}

//fijate que tenga añadido el string.h
t_list* obtener_instrucciones (char* path_relativo, char* basepath)
{
    char* path_completo = (path_relativo, basepath);
    FILE* archivo = validar_y_abrir_archivo(path_completo);
    if (archivo != NULL){
    t_list* lista_instrucciones = agregar_a_lista_con_archivo (archivo);
    free(path_completo);
    }
    else{
    free(path_completo);
    fclose(archivo);    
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
 * @brief responde a la instruccion del opcode con ese nombre
 * 
 * @param buffer del paquete, debe estar completo
 * @param basepath para concatenarlo y acceder
 */
void obtener_path_handler (t_buffer *buffer, char* basepath){
    uint32_t len_path;
    char* path = leer_string_de_buffer(buffer, &len_path);
    uint32_t pid = leer_uint32_de_buffer(buffer);
// t_pcb_memoria* procesoNuevo = crear_proceso (pid, path, basepath);//deberia hacer este log “## PID: <PID> - Proceso Creado”
    //agregar_proceso a lista de procesos
//   enviar_proceso_listo (pid); //esta funcion tiene problemas, hace el eliminar paquete cuando no deberia
    //tambien usa un op_code que no existe
    free(path);
}

void obtener_contexto_handler (t_buffer *buffer){
/*deserializa el buffer que tiene un pid 
busca en la lista de contextos un t_pcb_memory que tenga igual pcb
serializar ese pcb (CON LA QUE ESTA EN CONTEXTO)
enviar a la cpu
*/

}