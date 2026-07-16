#include "../include/memoria.h"

/**
 * @brief funcion que hace malloc, crea listas, inicializa semaforo
 * 
 * @param tamanio_inicial 
 */
memoria_t* inicializar_memoria_del_sistema (uint32_t tamanio_inicial){
    memoria_t* memoria_sist = malloc(sizeof(memoria_t));
    if (memoria_sist == NULL) {
        perror("No hay memoria suficiente para inicializar la memoria del sistema");
        exit(EXIT_FAILURE);
    }
    log_debug(logger, "llegue hasta la parte de mem_sistema");
    memoria_sist->tamanio_total = tamanio_inicial;
    memoria_sist->tamanio_libre = tamanio_inicial;
    memoria_sist->lista_huecos = list_create();
    memoria_sist->lista_memory_sticks = list_create();
    memoria_sist->lista_global_segmentos = list_create();
    pthread_mutex_init(&memoria_sist->mutex, NULL);
    return memoria_sist;
}

/**
 * @brief hace malloc, inicializa semaforo
 * 
 * @param tamanio 
 * @param socket 
 * @return memory_stick_t* 
 */
memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket, char* ip, char* puerto){
    log_debug(logger, "inicializando MS");
    memory_stick_t* ms = malloc(sizeof (memory_stick_t));
    if(ms == NULL) return NULL;

    ms->tamanio = tamanio;
    ms->socket_ms = socket;
    ms->ip = strdup(ip);
    ms->puerto = strdup(puerto);
    ms->estaActivo = true;
    ms->buffer = NULL;
    pthread_mutex_init(&ms->mutex_ms, NULL); 
    sem_init(&ms->sem_respuesta, 0, 0);
    ms->memory_stick_id = list_size(memoria_sistema->lista_memory_sticks);
    monitor_agregar_memory_stick_lista (ms);

    //crea el hilo de atencion
    pthread_t hilo_id;
    if (pthread_create(&hilo_id, NULL, atender_memory_stick, ms) != 0) {
        log_error(logger, "Fallo al crear hilo listener para MS");
        exit(EXIT_FAILURE);
    }
    pthread_detach(hilo_id);

    return ms;
}

/**
 * @brief funcion que agrega ms a memoria del sistema, modifica tamaños, agrega base al ms y crea un nuevo hueco
 * 
 * @param ms ms a agregar
 */
void monitor_agregar_memory_stick_lista (memory_stick_t* ms){
    pthread_mutex_lock(&memoria_sistema->mutex);

    int cantidad_sticks = list_size(memoria_sistema->lista_memory_sticks);
    if (cantidad_sticks == 0) ms->base = 0;
    else {
        memory_stick_t* ms_anterior = list_get(memoria_sistema->lista_memory_sticks, cantidad_sticks - 1);
        ms->base = ms_anterior->base + ms_anterior->tamanio;
    }
    memoria_sistema->tamanio_total += ms->tamanio;
    memoria_sistema->tamanio_libre += ms->tamanio;
    log_debug(logger, "MS agregada -> stick=%u total=%u libre=%u", ms->tamanio, memoria_sistema->tamanio_total, memoria_sistema->tamanio_libre);
    list_add(memoria_sistema->lista_memory_sticks, ms);
    hueco_t* nuevo_hueco = crear_hueco(ms->base, ms->tamanio);
    if(nuevo_hueco == NULL) {
        log_error(logger, "fallo la creacion de un hueco");
        pthread_mutex_unlock(&memoria_sistema->mutex);
        exit(EXIT_FAILURE);
    }
    list_add(memoria_sistema->lista_huecos, nuevo_hueco);
    consolidar_huecos();
    pthread_mutex_unlock(&memoria_sistema->mutex);

}

/**
 * @brief genera un hueco nuevo con malloc
 * 
 * @param base 
 * @param tamanio 
 * @return hueco_t* 
 */
hueco_t* crear_hueco(uint32_t base, uint32_t tamanio){
    hueco_t* nuevo_hueco = malloc(sizeof(hueco_t));
    
    if (nuevo_hueco == NULL) return NULL;
    
    nuevo_hueco->base = base;
    nuevo_hueco->tamanio = tamanio;
    return nuevo_hueco;
}

/**
 * @brief destruye un hueco, aplicable a funciones de listas de las commons
 * 
 * @param hueco
 */
void destruir_hueco(void* hueco){
    hueco_t* hueco_auxiliar = (hueco_t*) hueco;
    free(hueco_auxiliar);
}

/**
 * @brief Recorre los huecos para ver si hay algunos contiguos, en ese caso los une. NO USA SEMAFORO
 * 
 */
void consolidar_huecos() {
    list_sort(memoria_sistema->lista_huecos, comparar_bases_huecos);

    int i = 0;
    while (i < list_size(memoria_sistema->lista_huecos) - 1) { // debe estar dentro del while por el remove, que actualiza el size de la lista, -1 para que no compre al ultimo con nada

        hueco_t* hueco_actual = list_get(memoria_sistema->lista_huecos, i);
        hueco_t* hueco_siguiente = list_get(memoria_sistema->lista_huecos, i + 1);

        if ((hueco_actual->base + hueco_actual->tamanio) == hueco_siguiente->base) {
            hueco_actual->tamanio += hueco_siguiente->tamanio;
            hueco_t* hueco_a_borrar = list_remove(memoria_sistema->lista_huecos, i + 1);
            free(hueco_a_borrar);
        } //como el remove mueve los elementos de la lista (i+1 pasa a ser i), no hace falta hacer i++
        else i++;       
    }
    log_debug(logger, "Finalizo exitosamente la consolidacion de huecos");
}

/**
 * @brief bloquea mutex mem_sistema, funcion que realiza la compactacion
 * 
 */
void ejecutar_rutina_compactacion(){
    log_info(logger, "Inicia rutina de compactacion");
    usleep(delay_compactacion*1000);
    pthread_mutex_lock(&mutex_procesos);
    pthread_mutex_lock(&memoria_sistema->mutex);
    list_sort(memoria_sistema->lista_global_segmentos, comparar_bases_segmentos);
    uint32_t puntero_aux_base = 0;
    int cantidad_segmentos = list_size(memoria_sistema->lista_global_segmentos);
    for(int i = 0; i<cantidad_segmentos; i++)
    {
        segmento_t* segmento_aux = list_get(memoria_sistema->lista_global_segmentos, i);
        if(segmento_aux->base > puntero_aux_base){
            void* buffer_temporal = malloc(segmento_aux->tamanio);
            if(buffer_temporal == NULL) exit(EXIT_FAILURE);

            lectura_memory_stick_general(segmento_aux->pid, segmento_aux->base, segmento_aux->tamanio, buffer_temporal);
            escritura_memory_stick_general(segmento_aux->pid, puntero_aux_base, segmento_aux->tamanio, buffer_temporal);

            free(buffer_temporal);
            pthread_mutex_lock(&segmento_aux->mutex_segmento);
            segmento_aux->base = puntero_aux_base;
            pthread_mutex_unlock(&segmento_aux->mutex_segmento);
            actualizar_tabla_segmento_local(segmento_aux->pid, segmento_aux->id_segmento, segmento_aux->base, segmento_aux->tamanio);
            log_debug(logger, "Movi el segmento %u, su nueva base es %u", segmento_aux->id_segmento, segmento_aux->base);
        }
        puntero_aux_base += segmento_aux->tamanio;
    }
    //limpio huecos y creo uno nuevo con todo el espacio sobrante
    list_clean_and_destroy_elements(memoria_sistema->lista_huecos, destruir_hueco);
    if(puntero_aux_base < memoria_sistema->tamanio_total){
        hueco_t* nuevo_hueco = crear_hueco(puntero_aux_base, (memoria_sistema->tamanio_total - puntero_aux_base));
        if (nuevo_hueco != NULL) list_add(memoria_sistema->lista_huecos, nuevo_hueco);
    }
    log_debug(logger, "Termine la compactacion");
    pthread_mutex_unlock(&memoria_sistema->mutex);
    pthread_mutex_unlock(&mutex_procesos);
}

void actualizar_tabla_segmento_local(uint32_t pid, uint32_t id, uint32_t base, uint32_t tamanio){
    t_pcb_memoria* pcb = buscar_en_lista_por_pid(lista_procesos, pid);
    if(pcb != NULL){
        segmento_t *segmento = buscar_segmento_por_id(pcb, id);
        if(segmento != NULL){
            pthread_mutex_lock(&segmento->mutex_segmento);
            segmento->base = base;
            segmento->tamanio = tamanio;
            pthread_mutex_unlock(&segmento->mutex_segmento);
        }
    }
    else log_error(logger, "No se ha encontrado el pcb del pid brindado");
}

/**
 * @brief chequea que la base del primero sea menor que la base del segundo, usado para sort
 * 
 * @param un_segmento el 1, su base ha de ser menor 
 * @param otro_segmento 
 * @return true 
 * @return false 
 */
//castea a segmento_t(dado que debe ser void el argumento para usarlo en list sort)
bool comparar_bases_segmentos (void* un_segmento, void* otro_segmento){
    return ((segmento_t*) un_segmento)->base < ((segmento_t*) otro_segmento)->base;
}

/**
 * @brief chequea que la base del primer hueco sea menor que la del segundo, para sort
 * 
 * @param un_hueco 
 * @param otro_hueco 
 * @return true 
 * @return false 
 */
bool comparar_bases_huecos (void* un_hueco, void* otro_hueco){
    return ((hueco_t*) un_hueco)->base < ((hueco_t*) otro_hueco)->base;
}

/**
 * @brief Envía a una CPU la información de un Memory Stick conectado.
 * @param cpu CPU destino
 * @param ms Memory Stick conectado
 */

void enviar_plug_memory_stick(cpu_t* cpu, memory_stick_t* ms)
{
    t_buffer* buffer = crear_buffer(sizeof(uint32_t) * 4 + strlen(ms->ip) + strlen(ms->puerto));
    agregar_uint32_a_buffer(buffer, ms->memory_stick_id);
    agregar_uint32_a_buffer(buffer, ms->tamanio);
    agregar_string_a_buffer(buffer, strlen(ms->ip), ms->ip);
    agregar_string_a_buffer(buffer, strlen(ms->puerto),ms->puerto);
    t_paquete* paquete = crear_paquete(PLUG);
    paquete->buffer = buffer;
    pthread_mutex_lock(&cpu->mutex_cpu);
    enviar_paquete(paquete, cpu->socket_cpu);
    pthread_mutex_unlock(&cpu->mutex_cpu);
    eliminar_paquete(paquete);
}

/**
 * @brief Envía un PLUG a todas las CPUs conectadas.
 * @param ms Memory Stick recientemente conectado
 */

void informar_plug_a_todas_las_cpus(memory_stick_t* ms)
{
    pthread_mutex_lock(&mutex_cpus);
    int cantidad_cpus = list_size(lista_cpus);
    for(int i = 0; i < cantidad_cpus; i++)
    {
        cpu_t* cpu = list_get(lista_cpus, i);
        enviar_plug_memory_stick(cpu, ms);
    }
    pthread_mutex_unlock(&mutex_cpus);
}

void enviar_sticks_a_nueva_cpu(cpu_t* cpu){
    
    t_paquete* paquete = crear_paquete(TAM_MAX_SEGMENTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, tamanio_maximo_segmento);
    enviar_paquete(paquete, cpu->socket_cpu);
    eliminar_paquete(paquete);

    pthread_mutex_lock(&memoria_sistema->mutex);
    int cantidad_ms = list_size(memoria_sistema->lista_memory_sticks);
    for(int i = 0; i<cantidad_ms; i++){
        memory_stick_t* ms = list_get(memoria_sistema->lista_memory_sticks, i);
        enviar_plug_memory_stick(cpu, ms);
    }
    pthread_mutex_unlock(&memoria_sistema->mutex);
}

/**
 * @brief Libera todos los recursos asociados a un Memory Stick.
  * @param ms Puntero a la estructura del Memory Stick a destruir.
 */
/*
void destruir_memory_stick(memory_stick_t* ms)
{
    if(ms == NULL) return;
    free(ms->ip);
    free(ms->puerto);
    pthread_mutex_destroy(&ms->mutex_ms);
    free(ms);
}
*/