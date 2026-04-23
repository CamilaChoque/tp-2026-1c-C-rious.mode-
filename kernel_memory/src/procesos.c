#include "procesos.h"

//tengo que solucionar la entrega de la variable basepath, para no tener que mandarla siempre
void atender_recepcion_paquetes(int socket_cliente, char* basepath)
{
 t_paquete *paquete = llenar_paquete_para_deserializar(socket_cliente);

switch (paquete->codigo_operacion) {

    case OBTENER_PATH: {
        obtener_path_handler(paquete->buffer, basepath);
        eliminar_paquete(paquete);
    break;    
    }

    case OBTENER_CONTEXTO: {

    break;
    }

    case HANDSHAKE_ERROR: {
    
    break;    
    }
    default: 
}
}

//fijate que tenga añadido el string.h
t_list* obtener_instrucciones (char* path_relativo, char* basepath)
{
    char* path_completo = (path_relativo, basepath);
    FILE* archivo = validar_y_abrir_archivo(path_completo);
    if (archivo != NULL){
    t_list* lista_instrucciones = list_create();

    }


    free(path_completo);
    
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

t_list* agregar_a_lista_con_archivo (){

    
}

void obtener_path_handler (t_buffer *buffer, char* basepath){
    uint32_t len_path;
    char* path = leer_string_de_buffer(buffer, &len_path);
    uint32_t pid = leer_uint32_de_buffer(buffer);
    t_list* lista_instrucciones = obtener_instrucciones(path, basepath); 



}