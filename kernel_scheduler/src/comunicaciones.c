
#include "../include/comunicaciones.h"
#include "../include/serializacion.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"


void liberar_cpu(t_cpu *cpu_actual){
    if(cpu_actual!=NULL){
        pthread_mutex_lock(&mtx_cpus);
        if(cpu_actual->proceso_actual != NULL){
            log_debug(logger,"cpu liberada por %d",cpu_actual->proceso_actual->pid);
        }else{
            log_debug(logger,"cpu liberada (proceso destruido)");
        }
        cpu_actual->estado = LIBRE;
        cpu_actual->proceso_actual = NULL;
        pthread_mutex_unlock(&mtx_cpus);

        sem_post(&sem_hay_cpus_libre);
    }else{
        log_warning(logger,"No se recibió ninguna cpu para liberar");
    }
}

void enviar_IO(op_code operacion, t_pcb* proceso)
{
    pthread_mutex_lock(&mtx_ios);           
    t_io *io_pedida = (t_io*)obtener_elemento( ios_conectadas, por_io_id, &operacion);                            
    
    if(io_pedida==NULL){
        pthread_mutex_unlock(&mtx_ios);
        log_warning(logger, "no hay IO %s disponible para enviar mensaje",cod_op_a_string(operacion));
        return;
    }

    // pthread_mutex_lock(&mtx_ios);           
    // bool esta_libre = io_pedida->estado==LIBRE;                            
    // pthread_mutex_unlock(&mtx_ios);

    if (io_pedida->estado == LIBRE){
        // pthread_mutex_lock(&mtx_ios);
        io_pedida->proceso_actual = proceso;
        proceso->consumiendo_io=true;
        io_pedida->estado = OCUPADO;
        pthread_mutex_unlock(&mtx_ios);
        
        t_paquete *paquete = crear_paquete(operacion);

        switch (operacion)
        {
            case IO_SLEEP:
            {
                paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
                cargar_paquete_sleep(paquete, proceso->contexto_io);
                break;
            }
            case IO_STDOUT:
            {
                t_pedido_io_stdout *pedido = (t_pedido_io_stdout *)proceso->contexto_io;
                uint32_t tamanio = strlen(pedido->bytes) + 1;

                uint32_t tamanio_buffer = sizeof(uint32_t)*2*2 + tamanio; //tamanio+pid //tamanio+pid
                paquete->buffer = crear_buffer(tamanio_buffer);

                agregar_uint32_a_buffer(paquete->buffer,pedido->pid);
                agregar_uint32_a_buffer(paquete->buffer,tamanio);
                agregar_string_a_buffer(paquete->buffer, tamanio, pedido->bytes);
                break;
            }
                
            case IO_STDIN:
            {
                paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
                cargar_paquete_stdin(paquete, proceso->contexto_io);
                break;
            }
                
            default:
                log_warning(logger, "Operación invalida");
                eliminar_paquete(paquete);
                return;
        }
        enviar_paquete(paquete, io_pedida->socket_fd);
        eliminar_paquete(paquete);
    }
    else
    {
        pthread_mutex_unlock(&mtx_ios);
        log_warning(logger, "IO solicitada está ocupada, a esperar pid %d",proceso->pid);
        return;
    }
}

void enviar_KM(op_code operacion, void *arg)
{
    t_paquete *paquete = NULL;
    switch (operacion)
    {
        case ELIMINAR_SEGMENTO:{
            t_cxt_memoria* pedido = (t_cxt_memoria*) arg;
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
            agregar_uint32_a_buffer(paquete->buffer, pedido->pid);
            agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->id_segmento);
            break;
        }
        
        case CREAR_SEGMENTO:{
            t_cxt_memoria* pedido = (t_cxt_memoria*) arg;
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
            agregar_uint32_a_buffer(paquete->buffer, pedido->pid);
            agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->id_segmento);
            agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->tamanio);
            break;
        }
            
        case SYSCALL_STDIN:
        {
            t_pedido_km *pedido = (t_pedido_km*) arg;
            uint32_t longitud = strlen(pedido->caracteres_leidos);

            uint32_t tamanio_buffer = sizeof(uint32_t)*3+longitud; //pid,tamanio,direc + longitud
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(tamanio_buffer);
            
            agregar_uint32_a_buffer(paquete->buffer, pedido->pid);
            agregar_string_a_buffer(paquete->buffer, longitud, pedido->caracteres_leidos);
            agregar_uint32_a_buffer(paquete->buffer,pedido->direc_fisica);
        break;
        }

        case SYSCALL_STDOUT:
        {
            t_cxt_std *pedido = (t_cxt_std *)arg;
            uint32_t tamanio_buffer = (sizeof(uint32_t) * 2) + sizeof(int); // pid+direc_fisica+tamanio
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(tamanio_buffer);
            agregar_uint32_a_buffer(paquete->buffer, pedido->pid);
            agregar_uint32_a_buffer(paquete->buffer, pedido->tamanio);
            agregar_uint32_a_buffer(paquete->buffer, pedido->direc_fisica);
            break;
        }
        case SUSPENDER_PROCESO:
        case DES_SUSPENDER_PROCESO:
        {
            uint32_t pid = *(uint32_t *)arg;
            uint32_t tamanio_buffer = sizeof(uint32_t);
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(tamanio_buffer);
            agregar_uint32_a_buffer(paquete->buffer, pid);
            break; //Puse este break porque sino ejecuta todos los cambios pero sigue leyendo y pasa a validar_compactacion
        }
        case VALIDAR_COMPACTACION:{
            paquete = NULL;
            send(socket_kernel_memory,&operacion,sizeof(op_code),0); 
            log_info(logger,"## Inicio de compactación");
            break;
        }
        default: {
            log_warning(logger,"Operacion inexistente");
            break;
        }
    }

        if (paquete != NULL)
        {
            enviar_a_memoria_protegido(paquete);
            eliminar_paquete(paquete);
        }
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

void enviar_interrupcion(t_cpu *cpu, op_code operacion)
{
    t_paquete *paquete = crear_paquete(operacion); // se lo manda para que deje de trabajar la CPU
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, cpu->proceso_actual->pid);

    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
}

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

uint64_t obtener_time_actual_ms(){
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC,&time);
    return (uint64_t)(time.tv_sec * 1000) + (uint64_t)(time.tv_nsec / 1000000);
}

void enviar_a_memoria_protegido(t_paquete* paquete){
    pthread_mutex_lock(&mtx_socket_memoria);
    enviar_paquete(paquete, socket_kernel_memory);
    pthread_mutex_unlock(&mtx_socket_memoria);
}

void restaurar_proceso_consumidor_de_io(t_pcb *proceso_consumidor){
    if(proceso_consumidor != NULL){
        pthread_mutex_lock(&proceso_consumidor->mtx_pcb);
        log_debug(logger,"A restaurar proceso %d",proceso_consumidor->pid);
        
        if(proceso_consumidor->consumiendo_io)proceso_consumidor->consumiendo_io = false;

        if(proceso_consumidor->h_espera != 0){
            pthread_cancel(proceso_consumidor->h_espera);
            proceso_consumidor->h_espera = 0;
            log_info(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso_consumidor->pid);
        }

        if(proceso_consumidor->peticion_externa != NULL){
            free(proceso_consumidor->peticion_externa);
            proceso_consumidor->peticion_externa=NULL;
        }

        if(proceso_consumidor->contexto_io != NULL){
            free(proceso_consumidor->contexto_io);
            proceso_consumidor->contexto_io = NULL;
        }

        //lo pasamos a ready o susp_ready
        if(proceso_consumidor->estado==BLOCK){
            log_info(logger,"## (%d) Finalizó IO, pasa a READY",proceso_consumidor->pid);
            pasar_a_ready(proceso_consumidor);
        }else if(proceso_consumidor->estado==SUSP_BLOCK){ //mediano-plazo
            log_info(logger,"## (%d) Finalizó IO, pasa a SUSP-READY",proceso_consumidor->pid);
            pasar_a_susp_ready(proceso_consumidor);
        }
        pthread_mutex_unlock(&proceso_consumidor->mtx_pcb);
    }else{
        log_warning(logger, "## Proceso finalizó IO-STDIN, pero no existe. No pasa a READY");
    }
}