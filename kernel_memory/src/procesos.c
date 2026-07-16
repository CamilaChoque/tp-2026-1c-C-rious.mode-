#include "../include/procesos.h"

/**
 * @brief arma una lista de instrucciones, leyendo de archivo
 *
 * @param path_relativo para completar el basepath y acceder al archivo
 * @param basepath script dado en el .config
 * @return t_list* lista con las instrucciones completas o null
 */
t_list *obtener_lista_de_instrucciones(char *path_relativo, char *basepath)
{
    char *path_completo = concatenar_paths(path_relativo, basepath);
    log_debug(logger, "Path completo: %s", path_completo);
    if (path_completo == NULL)
    {
        return NULL;
    }
    FILE *archivo = validar_y_abrir_archivo(path_completo);
    log_debug(logger, "el archivo de instrucciones se abrió correctamente");
    if (archivo != NULL)
    {
        t_list *lista_instrucciones = agregar_a_lista_con_archivo(archivo);
        fclose(archivo);
        free(path_completo);
        return lista_instrucciones;
    }
    else
    {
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
FILE *validar_y_abrir_archivo(char *path_completo)
{
    FILE *archivo = fopen(path_completo, "r");
    if (archivo == NULL)
    {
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
char *concatenar_paths(char *path_relativo, char *basepath)
{
    size_t size_path_completo = strlen(basepath) + strlen(path_relativo) + 2;
    // seria util hacer un chequeo si alguno de los dos es NULL
    char *path_completo = malloc(size_path_completo);
    if (path_completo == NULL)
    {
        perror("Error de memoria al crear la ruta");
        return NULL;
    }
    snprintf(path_completo, size_path_completo, "%s/%s", basepath, path_relativo);
    log_debug(logger, "el path del archivo del proceso 0 es %s ", path_completo);
    return path_completo;
}

/**
 * @brief arma una lista con lineas sacadas de un archivo de texto
 *
 * @param archivo el archivo, que debe estar abierto
 * @return t_list* lista completa
 */
t_list *agregar_a_lista_con_archivo(FILE *archivo)
{
    int MAX_LONGITUD_LINEA = 256;
    char buffer_linea[MAX_LONGITUD_LINEA];
    t_list *lista_instrucciones = list_create();

    // fgets lee el archivo hasta un /n, devuelve NULL cuando termina de leer el archivo
    while (fgets(buffer_linea, sizeof(buffer_linea), archivo) != NULL)
    {
        // strcspn lee el buffer_linea hasta que encuentra el /n, el = /0 hace que lo pise
        buffer_linea[strcspn(buffer_linea, "\n")] = '\0';

        // podria hacer un if por si la instruccion que leyo esta vacia

        // hace el duplicate para que no se pisen los punteros al iterar el while
        char *linea_para_lista = strdup(buffer_linea);
        list_add(lista_instrucciones, linea_para_lista);
        // log_info(logger, "debug: agregue elementos a la lista en agregar_a_lista_con_archivo");
    }
    return lista_instrucciones;
}

/**
 * @brief crea un proceso
 *
 * @param pid del proceso
 * @param path en el que se encuentran sus instrucciones
 * @param directorio variable global
 * @param logger
 * @return t_pcb_memoria*
 */
t_pcb_memoria *crear_proceso(uint32_t pid, char *path, char *directorio, t_log *logger)
{
    t_pcb_memoria *auxiliar = malloc(sizeof(t_pcb_memoria));
    if (auxiliar == NULL)
    {
        return NULL;
    }
    pthread_mutex_init(&(auxiliar->mutex_t_pcb_memoria), NULL);
    auxiliar->pid = pid;
    auxiliar->registros = malloc(sizeof(t_registros));
    if(auxiliar->registros==NULL){
        log_error(logger, "fallo el malloc en la creacion del PCB en registros");
        pthread_mutex_destroy(&(auxiliar->mutex_t_pcb_memoria));
        free(auxiliar);
        return NULL;
    }
    memset(auxiliar->registros, 0, sizeof(t_registros));
    auxiliar->instrucciones = obtener_lista_de_instrucciones(path, directorio);
    if (auxiliar->instrucciones == NULL)
    {
        log_error(logger, "No se pudieron cargar las instrucciones del proceso");
        free(auxiliar->registros);
        pthread_mutex_destroy(&(auxiliar->mutex_t_pcb_memoria));
        free(auxiliar);
        return NULL;
    }
    auxiliar->tabla_de_segmentos = list_create();
    if (auxiliar->tabla_de_segmentos == NULL)
    {
        log_error(logger, "Falló la creación de la tabla de segmentos");
        list_destroy_and_destroy_elements(auxiliar->instrucciones, free);
        free(auxiliar->registros);
        pthread_mutex_destroy(&(auxiliar->mutex_t_pcb_memoria));
        free(auxiliar);
        return NULL;
    }
    log_info(logger, "## PID: %u - Proceso Creado", pid);
    return auxiliar;
}

/**
 * @brief recorre una lista de procesos en base a un pid, buscando un pcb
 *
 * @param lista_procesos
 * @param pid_buscado
 * @return t_pcb_memoria* o null si no lo encuentra
 */
t_pcb_memoria *buscar_en_lista_por_pid(t_list *lista_procesos, uint32_t pid_buscado)
{
    int cantidad_procesos = list_size(lista_procesos);
    for (int i = 0; i < cantidad_procesos; i++)
    {
        t_pcb_memoria *pcb_actual = list_get(lista_procesos, i);

        if (pcb_actual->pid == pid_buscado)
        {
            return pcb_actual;
        }
    }
    return NULL;
}

/**
 * @brief inicializa la estructura contexto en base a un pcb
 *
 * @param pcb
 * @return t_contexto*
 */
t_contexto *armar_contexto_con_pcb(t_pcb_memoria *pcb)
{
    pthread_mutex_lock(&pcb->mutex_t_pcb_memoria);
    t_contexto *auxiliar = malloc(sizeof(t_contexto));
    if(auxiliar==NULL){
        pthread_mutex_unlock(&pcb->mutex_t_pcb_memoria);
        log_error(logger, "fallo el malloc");
        exit(EXIT_FAILURE);
    }
    auxiliar->registros = malloc(sizeof(t_registros));
    if(auxiliar->registros==NULL){
        pthread_mutex_unlock(&pcb->mutex_t_pcb_memoria);
        log_error(logger, "fallo el malloc");
        exit(EXIT_FAILURE);
    }
    auxiliar->tabla_segmentos = malloc(sizeof(*(auxiliar->tabla_segmentos)));
    if(auxiliar->tabla_segmentos==NULL){
        pthread_mutex_unlock(&pcb->mutex_t_pcb_memoria);
        log_error(logger, "fallo el malloc");
        exit(EXIT_FAILURE);
    }
    auxiliar->pid = pcb->pid;
    memcpy(auxiliar->registros, pcb->registros, sizeof(t_registros));
    auxiliar->tabla_segmentos->segmentos = crear_lista_segmentos_para_cpu(pcb->tabla_de_segmentos);
    pthread_mutex_unlock(&pcb->mutex_t_pcb_memoria);
    return auxiliar;
}

/**
 * @brief Libera todas las estructuras asociadas a un proceso
 * @param pcb
 */

void destruir_proceso(t_pcb_memoria *pcb)
{
    list_destroy_and_destroy_elements(pcb->instrucciones, free);

    if(pcb->tabla_de_segmentos != NULL)
    {
        list_destroy(pcb->tabla_de_segmentos);
    }
    free(pcb->registros);
    pthread_mutex_destroy(&pcb->mutex_t_pcb_memoria);
    free(pcb);
}

void liberar_segmento(segmento_t* segmento)
{
    hueco_t* nuevo_hueco = crear_hueco(segmento->base, segmento->tamanio);
    list_add(memoria_sistema->lista_huecos, nuevo_hueco);
    liberar_memoria(segmento->tamanio);
    eliminar_segmento_lista_global(segmento);
    if(segmento->bloques_swap != NULL){
        pthread_mutex_lock(&swap->mutex_bitmap);
        for (int i = 0; i < segmento->cantidad_bloques_swap; i++){
            int bloque_a_liberar = segmento->bloques_swap[i];
            bitarray_clean_bit(swap->bitmap_bloques, bloque_a_liberar);
        }
        pthread_mutex_unlock(&swap->mutex_bitmap);
        free(segmento->bloques_swap);
    }
    pthread_mutex_destroy(&segmento->mutex_segmento);
    free(segmento);
}





cpu_t* inicializar_cpu(uint32_t id, int socket){
    cpu_t* cpu = malloc(sizeof(cpu_t));
    pthread_mutex_init(&cpu->mutex_cpu, NULL);
    cpu->cpuID = id;
    cpu->socket_cpu = socket;
    return cpu;
}

/**
 * @brief usa semaforos para agregar un cpuid a la lista de cpus
 *
 * @param pid
 */
void monitor_agregar_cpu_a_lista(cpu_t* cpu)
{
    pthread_mutex_lock(&mutex_cpus);
    list_add(lista_cpus, cpu);
    pthread_mutex_unlock(&mutex_cpus);
}
/**
 * @brief usa semaforos para eliminar y liberar un cpuid de la lista de cpus
 *
 * @param pid_a_eliminar
 */
void monitor_eliminar_cpu_de_lista(cpu_t* cpu)
{
    cpu_t* cpu_eliminada = NULL;
    pthread_mutex_lock(&mutex_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++)
    {
        cpu_t* cpu_en_lista = list_get(lista_cpus, i);
        if (cpu_en_lista->cpuID == cpu->cpuID)
        {
            cpu_eliminada = list_remove(lista_cpus, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_cpus);
    if (cpu_eliminada != NULL)
    {
        pthread_mutex_destroy(&cpu_eliminada->mutex_cpu);
        close(cpu_eliminada->socket_cpu);
        free(cpu_eliminada);
    }
}