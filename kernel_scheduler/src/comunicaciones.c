#include "../include/comunicaciones.h"
#include "../include/serializacion.h"


int socket_cpu;
int socket_io;
uint32_t pid_a_buscar;
int socket_a_buscar;

void *atender_cliente(void *arg)
{
    int socket_cliente = *(int *)arg;
    free(arg);
    
    op_code cod_op = recibir_operacion(socket_cliente);
    
    if(cod_op==HANDSHAKE_ERROR || cod_op==-1){
        close(socket_cliente);
        return NULL;
    }
    switch (cod_op)
    {
        case CPU:
        {
            
            t_buffer *buffer_recibido = obtener_buffer(socket_cliente);
            uint32_t id_cpu = *(uint32_t*)(buffer_recibido->stream);
            liberar_buffer(buffer_recibido);

            t_cpu *cpu = malloc(sizeof(t_cpu));
            cpu->socket = socket_cliente;
            cpu->id = (int)id_cpu;
            cpu->proceso_actual = NULL;

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            sem_post(&sem_hay_cpu_libre);

            log_info(logger, "## CPU %d Conectada", id_cpu);

            // ponerlo en una funcion para que sea mas claro: linea 46 al 48
            t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            respuesta->buffer = crear_buffer(0);
            enviar_paquete(respuesta, socket_cliente);
            eliminar_paquete(respuesta);

            int *socket_cpu_hilo = malloc(sizeof(int));
            *socket_cpu_hilo = socket_cliente;
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_cpu, socket_cpu_hilo);
            pthread_detach(hilo_cpu);
            
            return NULL;
        }

        case IO:
        {
            t_buffer *buffer_recibido = obtener_buffer(socket_cliente);
            int id_io = *(int *)(buffer_recibido->stream);
            liberar_buffer(buffer_recibido);

            t_io *io = malloc(sizeof(t_io));
            io->socket_fd = socket_cliente;
            io->io_id = id_io;
            io->estado = LIBRE;
            io->proceso_actual=NULL;

            pthread_mutex_lock(&mtx_ios);
            list_add(ios_conectadas, io);
            pthread_mutex_unlock(&mtx_ios);

            log_info(logger, "## IO %d Conectada", id_io);

            t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            respuesta->buffer = crear_buffer(0);
            enviar_paquete(respuesta, socket_cliente);
            eliminar_paquete(respuesta);

                // t_io *io_hilo = malloc(sizeof(t_io));
                // *io_hilo = *io;
                pthread_t hilo_io;
                pthread_create(&hilo_io, NULL, atender_io, io);
                pthread_detach(hilo_io);
            return NULL;
        }
        default:
        {
            log_error(logger, "Operacion desconocida.");
            close(socket_cliente);
            return NULL;
        }
    }
}


void *atender_io(void *arg)
{
    t_io *io = (t_io *)arg;
    int socket = io->socket_fd;

    log_info(logger, "Se conecto io %d al kernel en socket %d",io->io_id, socket);
    pthread_mutex_lock(&mtx_ios);
    t_io *io_actual = (t_io*)obtener_elemento(ios_conectadas, por_io, &socket);
    pthread_mutex_unlock(&mtx_ios);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);
        /*
        no se usa mas adelante asi que no es necesario
        uint32_t pid = recv_pid(socket);
        pthread_mutex_lock(&mtx_block);
        t_pcb* proceso = (t_pcb*) obtener_elemento(l_block,por_pid,&pid);
        pthread_mutex_unlock(&mtx_block);
        */

        if(cod_op==HANDSHAKE_ERROR || cod_op==-1) break; 

        switch (cod_op)
        {
            case FIN_IO_STDIN:
            {
                uint32_t pid_obtenido = recv_pid(socket);
                pthread_mutex_lock(&mtx_block);
                t_pcb* proceso_encontrado = (t_pcb*) obtener_elemento(l_block,por_pid,&pid_obtenido);
                pthread_mutex_unlock(&mtx_block);


                if(io_actual->proceso_actual->pid==pid_obtenido){
                    t_cxt_std *contexto_del_proceso=(t_cxt_std*)proceso_encontrado->contexto_io;

                    t_pedido_km *pedido = malloc(sizeof(t_pedido_km));
                    pedido->pid = pid_obtenido;
                    pedido->caracteres_leidos = recv_string(socket);
                    pedido->direc_fisica = contexto_del_proceso->direc_fisica;

                    log_info(logger,"## (%u) Finalizó IO, no pasa a READY falta guardarlos en memoria",io_actual->proceso_actual->pid);
                    enviar_KM(SYSCALL_STDIN,pedido); //no paso a ready hasta que km me confirme
                }else{
                    log_warning(logger,"No se encuentra registrado que IO %d trabaja con el pid %d recibido",socket,pid_obtenido);
                    pthread_mutex_lock(&mtx_block);
                    t_pcb* proceso_obtenido = obtener_elemento(l_block,por_pid,&pid_obtenido);
                    pthread_mutex_unlock(&mtx_block);
                    if(proceso_obtenido!=NULL){
                        pasar_a_exit(proceso_obtenido,NULL,"Inconsistencia, proceso que no pidió IO STDOUT"); //NULL xq no hay CPU que esta trabajando ya que es FIN_IO
                    }
                    
                }
                
                break;
            }
            case FIN_IO_SLEEP:
            case FIN_IO_STDOUT:{
                uint32_t pid_obtenido = recv_pid(socket);
                if(io_actual->proceso_actual->pid==pid_obtenido)
                {
                    pthread_mutex_lock(&mtx_block);
                    t_pcb* proceso_extraido = (t_pcb*) extraer_elemento(l_block, por_pid, &io_actual->proceso_actual->pid);
                    pthread_mutex_unlock(&mtx_block);

                    if(proceso_extraido != NULL && proceso_extraido->h_espera != 0)
                    {
                        pthread_cancel(proceso_extraido->h_espera);
                        log_info(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso_extraido->pid);
                    }

                    if(proceso_extraido->contexto_io != NULL)
                    {
                        free(proceso_extraido->contexto_io);
                        proceso_extraido->contexto_io = NULL;
                    }
                    
                        log_info(logger,"## (%d) Finalizó IO, pasa a READY",io_actual->proceso_actual->pid);
                    if(proceso_extraido->estado==BLOCK){
                        pasar_a_ready(proceso_extraido);
                    }else if(proceso_extraido->estado==SUSP_BLOCK){ //mediano-plazo
                        log_info(logger,"## (%d) Finalizó IO, pasa a SUSP-READY",io_actual->proceso_actual->pid);
                        pasar_a_susp_ready(proceso_extraido);
                    }

                }else{
                    log_warning(logger,"No se encuentra registrado que IO %d trabaja con el pid %d recibido",socket,pid_obtenido);
                    pthread_mutex_lock(&mtx_block);
                    t_pcb* proceso_obtenido = obtener_elemento(l_block,por_pid,&pid_obtenido);
                    pthread_mutex_unlock(&mtx_block);
                    if(proceso_obtenido!=NULL){
                        pasar_a_exit(proceso_obtenido,NULL,"Inconsistencia, proceso que no pidió IO STDOUT"); //NULL xq no hay CPU que esta trabajando ya que es FIN_IO
                    }
                    
                }
                break;
            }
            default:
            {
                log_error(logger, "Operacion desconocida desde IO socket %d", socket);
                break;
            }
        }

        if(cod_op == FIN_IO_STDIN || cod_op == FIN_IO_SLEEP || cod_op == FIN_IO_STDOUT)
        {
            io_actual->proceso_actual = NULL;
            io_actual->estado = LIBRE;

            atender_siguiente_en_espera(io_actual->io_id);
        }

    }
        
        log_info(logger, "IO desconectada, socket %d", socket);
        
        //preparamos datos para liberarlo
        t_pcb *proceso_afectado=NULL;
        if(io_actual->proceso_actual != NULL){ //por si se descontecto sin tener un proceso asignaod
            uint32_t pid_afectado = io_actual->proceso_actual->pid;
            pthread_mutex_lock(&mtx_block);
            proceso_afectado= extraer_elemento(l_block,por_pid,&pid_afectado);
            pthread_mutex_unlock(&mtx_block);
        }
        pthread_mutex_lock(&mtx_ios);
        t_io* io_desconectada= extraer_elemento(ios_conectadas,por_io,io_actual);
        pthread_mutex_unlock(&mtx_ios);

        free(io_desconectada);
        pasar_a_exit(proceso_afectado,NULL,"desconexión de io");
        close(socket);
        return NULL;
}

void aceptar_conexion(int socket_cliente)
{
    pthread_t hilo_cliente;
    int *socket_cliente_hilo = malloc(sizeof(int));
    *socket_cliente_hilo = socket_cliente;
    int result = pthread_create(&hilo_cliente, NULL, atender_cliente, socket_cliente_hilo);
    
    if (result != 0)
    {
        perror("Error creando hilo");
        close(socket_cliente);
        free(socket_cliente_hilo);
    }else{
        pthread_detach(hilo_cliente);
    }
}

void iniciar_detencion_cpu(void (*operacion)(void*)){
    pthread_mutex_lock(&mtx_cpus);
    t_list *cpu_ocupadas = list_filter(cpus_conectadas,esta_ocupada_cpu);
    list_iterate(cpu_ocupadas,operacion);
    list_destroy(cpu_ocupadas);
    pthread_mutex_unlock(&mtx_cpus);
}

void finalizar_procesos(){
    
    iniciar_detencion_cpu(enviar_desalojo_corrupcion);
    
    pthread_mutex_lock(&mtx_cpus);
    bool estan_libres = list_all_satisfy(cpus_conectadas,esta_disponible_cpu);
    pthread_mutex_unlock(&mtx_cpus);
    if(estan_libres){
        list_clean_and_destroy_elements(l_block,finalizar_proceso_por_bsod);
        list_clean_and_destroy_elements(l_exec,finalizar_proceso_por_bsod);
        queue_clean_and_destroy_elements(cola_desalojados_corrupcion,finalizar_proceso_por_bsod);
        queue_clean_and_destroy_elements(cola_new,finalizar_proceso_por_bsod);

        int i = 0;
        while(i < cantidad_de_colas)
        {
            pthread_mutex_lock(&mtx_colas_ready[i]);
            queue_clean_and_destroy_elements(colas_ready[i],finalizar_proceso_por_bsod);
            pthread_mutex_unlock(&mtx_colas_ready[i]);

        pthread_mutex_lock(&mtx_colas_desalojados[i]);
        queue_clean_and_destroy_elements(colas_desalojados_compactacion[i],finalizar_proceso_por_bsod);
        pthread_mutex_unlock(&mtx_colas_desalojados[i]);

            i++;
        }
    
    }
    
}

/*RECEPCIONES*/

uint32_t recv_pid(int socket)
{
    t_buffer *buffer = obtener_buffer(socket); // bytes del sockets: me tiene que pasar texto y longitud
    u_int32_t pid;
    if(buffer->size==0){
        liberar_buffer(buffer);
        return -1;
    }
    leer_buffer(buffer, &(pid), sizeof(u_int32_t));

    liberar_buffer(buffer);
    return pid;
}



char* recv_string(int socket){ //generico para reutilizarlo
    t_buffer* buffer = obtener_buffer(socket); // bytes del sockets: me tiene que pasar texto y longitud
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    u_int32_t longitud;
    leer_buffer(buffer, &longitud, sizeof(u_int32_t));

    char *caracteres_leidos = malloc(longitud + 1);

    leer_buffer(buffer,caracteres_leidos,longitud);
    caracteres_leidos[longitud]='\0';
    liberar_buffer(buffer);
    return caracteres_leidos;
}
/*ENVIOS*/

void enviar_desalojo_compactacion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;
    enviar_interrupcion(cpu,DESALOJAR_POR_COMPACTACION);
}
void enviar_desalojo_corrupcion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;
    enviar_interrupcion(cpu,DESALOJAR_POR_CORRUPCION);
}


void enviar_interrupcion(t_cpu *cpu, op_code operacion)
{
    t_paquete *paquete = crear_paquete(operacion); // se lo manda para que deje de trabajar la CPU
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, cpu->proceso_actual->pid);

    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
}

void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso)
{
    t_paquete *paquete = crear_paquete(EJECUTAR_PROCESO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    uint32_t pid_enviar = proceso->pid;

    agregar_uint32_a_buffer(paquete->buffer, pid_enviar);
    enviar_paquete(paquete, cpu_disponible->socket);
    eliminar_paquete(paquete);
}

void cargar_paquete_sleep(t_paquete *paquete, void *arg)
{
    t_cxt_sleep *contexto = (t_cxt_sleep *)arg;
    agregar_uint32_a_buffer(paquete->buffer, contexto->pid);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->tiempo);
}
void cargar_paquete_stdin(t_paquete *paquete, void *arg)
{
    t_cxt_std *contexto = (t_cxt_std *)arg;
    agregar_uint32_a_buffer(paquete->buffer, contexto->pid);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->tamanio);
}

void atender_siguiente_en_espera(op_code operacion_liberada)
{

    // buscamos al 1er proceso que este esperando esa peticion
    pthread_mutex_lock(&mtx_block);
    t_pcb *proceso = extraer_elemento(l_block, por_operacion, &operacion_liberada);
    pthread_mutex_unlock(&mtx_block);
    if(proceso!=NULL){
        enviar_IO(operacion_liberada, proceso->contexto_io);
    }else{
        pthread_mutex_lock(&mtx_ios);
        t_io *io_actual = (t_io*)obtener_elemento(ios_conectadas, por_io_id, &operacion_liberada);
        pthread_mutex_unlock(&mtx_ios);
        io_actual->estado=LIBRE;
        io_actual->proceso_actual=NULL;
    }
    
}

