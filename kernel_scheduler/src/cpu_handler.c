#include "../include/cpu_handler.h"
#include "../include/planificacion.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"
#include "../include/serializacion.h"

void *atender_cpu(void *arg)
{
    
    int socket = *(int *)arg;
    free(arg);

    pthread_mutex_lock(&mtx_cpus);
    t_cpu *cpu_actual = (t_cpu *)obtener_elemento(cpus_conectadas, por_cpu, &socket);
    pthread_mutex_unlock(&mtx_cpus);
    
    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);
        
        if(cod_op==HANDSHAKE_ERROR || cod_op==-1) break;
        //uint32_t pid_recibido = recv_pid(socket);
        //t_pcb* proceso_elegido = obtener_elemento(l_exec,por_pid,pid_recibido);
        switch (cod_op)
        {

            case SYSCALL_MUTEX_CREATE:
            {
                if(cpu_actual!=NULL){
                    pthread_mutex_lock(&mtx_cpus);
                    cpu_actual->estado = LIBRE;
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);
                    sem_post(&sem_hay_cpu_libre);
                }

                t_mutex *contexto = recv_contexto_mutex(socket);

                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &contexto->proceso_actual->pid);
                pthread_mutex_unlock(&mtx_exec);

                mutex_create(contexto);
                pasar_a_ready(proceso);

                
                break;
                
            }
            case SYSCALL_MUTEX_UNLOCK:
            {
                if(cpu_actual!=NULL){
                    pthread_mutex_lock(&mtx_cpus);
                    cpu_actual->estado = LIBRE;
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);
                    sem_post(&sem_hay_cpu_libre);
                }

                t_mutex *contexto = recv_contexto_mutex(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                mutex_unlock(contexto);
                break;
            }
            case SYSCALL_MUTEX_LOCK:
            {
                if(cpu_actual!=NULL){
                    pthread_mutex_lock(&mtx_cpus);
                    cpu_actual->estado = LIBRE;
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);
                    sem_post(&sem_hay_cpu_libre);
                }
                t_mutex *contexto = recv_contexto_mutex(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                cpu_actual->proceso_actual->uso_mutex=contexto->nombre;
                mutex_lock(contexto);
                break;
            }
            case SYSCALL_MEM_ALLOC:
            {
                t_cxt_memoria *contexto = recv_cxt_mem_alloc(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                //no desvinculamos al proceso porque luego el proceso-solicitante debe volver a la CPU + CPU se mantiene como 'ocupado'
                enviar_KM(CREAR_SEGMENTO, contexto);
                break;
            }

            case SYSCALL_MEM_FREE:
            {
                t_cxt_memoria *contexto = recv_cxt_mem_free(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                enviar_KM(ELIMINAR_SEGMENTO, contexto);
                break;
            }

            case SYSCALL_IO_SLEEP:
            {
                pthread_mutex_lock(&mtx_cpus);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&mtx_cpus);

                t_cxt_sleep *contexto = recv_contexto_sleep(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_SLEEP;
                proceso->contexto_io = contexto;

                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

                // pthread_mutex_lock(&mtx_ios);
                // op_code op_buscada = IO_SLEEP; 
                // t_io *io_sleep = (t_io*)obtener_elemento(ios_conectadas, por_io_id, &op_buscada);
                // pthread_mutex_unlock(&mtx_ios);

                // bool esta_libre = (io_sleep != NULL && io_sleep->estado == LIBRE);

                // if (esta_libre)
                // { 
                    enviar_interrupcion(cpu_actual, INTERRUPCION);
                    enviar_IO(IO_SLEEP, proceso);
                // }
            
                pasar_a_block(proceso, cpu_actual);
                break;
        }

            case SYSCALL_IO_STDIN:
            {
                pthread_mutex_lock(&mtx_cpus);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&mtx_cpus);


                t_cxt_std *contexto = recv_contexto_std(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_STDIN;
                proceso->contexto_io = contexto;

                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

                pthread_mutex_lock(&mtx_ios);
                op_code op_buscada = IO_STDIN;
                t_io *io_stdin = (t_io*)obtener_elemento(ios_conectadas,por_io_id,&op_buscada);
                pthread_mutex_unlock(&mtx_ios);

                bool esta_libre = (io_stdin != NULL && io_stdin->estado == LIBRE);

                if(esta_libre)
                {
                    enviar_IO(IO_STDIN,proceso);
                }
                pasar_a_block(proceso, cpu_actual);
                break;
        }

            case SYSCALL_IO_STDOUT:
            {   
                pthread_mutex_lock(&mtx_cpus);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&mtx_cpus);

                t_cxt_std *contexto = recv_contexto_std(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_STDOUT;
                proceso->contexto_io = contexto;

                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));
 
                pthread_mutex_lock(&mtx_ios);
                op_code op_buscada = IO_STDOUT;
                t_io *io_stdin = (t_io*)obtener_elemento(ios_conectadas,por_io_id,&op_buscada);
                pthread_mutex_unlock(&mtx_ios);

                bool esta_libre = (io_stdin != NULL && io_stdin->estado == LIBRE);

                if(esta_libre)
                {
                    enviar_KM(SYSCALL_IO_STDOUT,contexto);
                }
                

                pasar_a_block(proceso, cpu_actual);
                break;
            }
            case SYSCALL_INIT_PROC: //iniciar proceso pero no significa que el proceso actual termine
            {
                if(cpu_actual!=NULL){
                    pthread_mutex_lock(&mtx_cpus);
                    cpu_actual->estado = LIBRE;
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);
                    sem_post(&sem_hay_cpu_libre);
                }
                t_cxt_init *contexto = recv_contexto_init(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                
                crear_proceso(contexto->prioridad, contexto->path_intrucciones);

                pthread_mutex_lock(&mtx_exec);
                bool no_hay_exec = list_is_empty(l_exec);
                if(!no_hay_exec){
                    t_pcb *proceso_obtenido = (t_pcb *)extraer_elemento(l_exec,por_pid,&(contexto->pid));
                    pasar_a_ready(proceso_obtenido);
                }
                pthread_mutex_unlock(&mtx_exec);
                break;
            }
            case SYSCALL_EXIT:
            {
                pthread_mutex_lock(&mtx_cpus);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&mtx_cpus);

                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);
                if (proceso == NULL)
                {
                    pthread_mutex_lock(&mtx_block);
                    t_pcb *proceso = (t_pcb*)extraer_elemento(l_block, por_pid, &pid_buscado);
                    pthread_mutex_unlock(&mtx_block);
                }
                
                //preguntamos otra vez
                if(proceso==NULL){
                    log_warning(logger, "No se encontro el PID %d en l_exec", pid_buscado);
                }else{
                    pasar_a_exit(proceso, cpu_actual, "SUCCESS");
                }
                
                break;
            }

            case PROCESO_DESALOJADO_FIN_QUANTUM:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if (proceso != NULL)
                    {
                        log_info(logger, "## (%d) - Desalojado por fin de quantum", proceso->pid);
                        pasar_a_ready(proceso);
                    }
                    else
                    {
                        log_warning(logger, "No se encontro el PID %d en l_exec durante el desalojo", proceso->pid);
                    }

                    if(cpu_actual!=NULL){
                        pthread_mutex_lock(&mtx_cpus);
                        cpu_actual->estado = LIBRE;
                        cpu_actual->proceso_actual = NULL;
                        pthread_mutex_unlock(&mtx_cpus);
                        sem_post(&sem_hay_cpu_libre);
                    }
                
                break;
            }
            
            case PROCESO_DESALOJADO_PRIORIDAD:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado == -1)
                {
                    log_warning(logger,"Error al recibir el pedido o CPU se desconectó");
                break;
                }

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec,por_pid,&pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso != NULL)
                {
                    log_info(logger,"## (%u) Vuelve a READY por desalojo de prioridad",proceso->pid);
                    pasar_a_ready(proceso);
                }
                else
                {
                    log_warning(logger, "No se encontro el PID %d en l_exec durante el desalojo por prioridad",pid_buscado);
                }

                if(cpu_actual != NULL)
                {
                    pthread_mutex_lock(&mtx_cpus);
                    cancelar_quantum(cpu_actual);
                    cpu_actual->estado = LIBRE;
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);                    
                    sem_post(&sem_hay_cpu_libre);
                }
                break;
            }

            case PROCESO_DESALOJADO_COMPACTACION:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso != NULL)
                {   
                    proceso->estado = READY; //Aca hacemos un pasar_a_ready pero reducido, excepcional para ingresar a las colas auxiliares, tambien podria modularizarlo, pero como solo se usa aca, lo escribi directamente
                    int i = proceso->prioridad_actual;

                    pthread_mutex_lock(&mtx_colas_desalojados[i]);
                    queue_push(colas_desalojados_compactacion[i],proceso);
                    pthread_mutex_unlock(&mtx_colas_desalojados[i]);
                
                    log_info(logger, "## (%d) Pasa a la cola auxiliar READY por compactacion",proceso->pid);
                    sem_post(&sem_hay_proceso_ready);   // Este mutex es para que responda al sem_wait dentro del planificador_corto_plazo 
                }


                pthread_mutex_lock(&mtx_cpus);
                cancelar_quantum(cpu_actual);
                cpu_actual->estado = LIBRE;
                cpu_actual->proceso_actual = NULL;
                int estan_libres = list_count_satisfying(cpus_conectadas,esta_disponible_cpu);
                int cpus_totales = list_size(cpus_conectadas);
                pthread_mutex_unlock(&mtx_cpus);
            
                if( estan_libres == (cpus_totales-1)){ //menos uno xq no estamos contando a la CPU que marca como OCUPADO que del proceso-solicitante
                    enviar_KM(VALIDAR_COMPACTACION,NULL);
                }else{
                    sem_post(&sem_hay_cpu_libre);
                }
                
                break;
            }
            case PROCESO_DESALOJADO_CORRUPCION:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                pthread_mutex_lock(&mtx_desalojados_corrupcion);
                queue_push(cola_desalojados_corrupcion,proceso);
                pthread_mutex_unlock(&mtx_desalojados_corrupcion);
                break;
            }
            default:
            {
                log_error(logger, "Operacion desconocida desde CPU socket %d", socket);
                break;
            }
            
        }
    }
    
    
    //preparamos datos para liberarlo
    t_pcb *proceso_afectado=NULL;
    if(cpu_actual->proceso_actual != NULL){ //por si se descontecto sin tener un proceso asignado
        uint32_t pid_afectado = cpu_actual->proceso_actual->pid;
        pthread_mutex_lock(&mtx_exec);
        proceso_afectado= extraer_elemento(l_exec,por_pid,&pid_afectado);
        pthread_mutex_unlock(&mtx_exec);
    }
    pthread_mutex_lock(&mtx_cpus);
    t_cpu* cpu_desconectada= extraer_elemento(cpus_conectadas,por_cpu,cpu_actual);
    pthread_mutex_unlock(&mtx_cpus);

    free(cpu_desconectada);
    pasar_a_exit(proceso_afectado,NULL,"desconexión de cpu");
    close(socket);
    return NULL;
}



t_cxt_std *recv_contexto_std(int socket_cliente)
{
    t_cxt_std *solicitud = malloc(sizeof(t_cxt_std));
    t_buffer *buffer = obtener_buffer(socket_cliente); // bytes del sockets
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    leer_buffer(buffer, &(solicitud->pid), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->direc_fisica), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->tamanio), sizeof(int));
    
    liberar_buffer(buffer);
    return solicitud;
}
t_cxt_sleep *recv_contexto_sleep(int socket_cliente)
{
    t_buffer *buffer = obtener_buffer(socket_cliente); // bytes del sockets
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    t_cxt_sleep *solicitud = malloc(sizeof(t_cxt_sleep));

    leer_buffer(buffer, &(solicitud->pid), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->tiempo), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}


t_mutex *recv_contexto_mutex(int socket_cliente)
{
    t_buffer* buffer = obtener_buffer(socket_cliente); 
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    t_mutex *solicitud = malloc(sizeof(t_mutex));
    
    leer_buffer(buffer, &solicitud->proceso_actual->pid, sizeof(uint32_t));

    uint32_t len_nombre;
    leer_buffer(buffer, &len_nombre, sizeof(uint32_t));

    solicitud->nombre = malloc(len_nombre+1);
    leer_buffer(buffer, solicitud->nombre, len_nombre);
    solicitud->nombre[len_nombre]='\0';

    liberar_buffer(buffer);
    return solicitud;
}

t_cxt_memoria *recv_cxt_mem_alloc(int socket_cliente)
{
    t_cxt_memoria *solicitud = malloc(sizeof(t_cxt_memoria));
    t_buffer *buffer= obtener_buffer(socket_cliente); // bytes del sockets
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    leer_buffer(buffer, &(solicitud->pid), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->id_segmento), sizeof(int));
    leer_buffer(buffer, &(solicitud->tamanio), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}

t_cxt_memoria *recv_cxt_mem_free(int socket_cliente)
{
    t_cxt_memoria *solicitud = malloc(sizeof(t_cxt_memoria));
    t_buffer *buffer= obtener_buffer(socket_cliente); // bytes del sockets
    if(buffer->size==0){
        liberar_buffer(buffer);
        return NULL;
    }
    leer_buffer(buffer, &(solicitud->pid), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->id_segmento), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}

t_cxt_init *recv_contexto_init(int socket_cliente)
{
    t_cxt_init *solicitud = malloc(sizeof(t_cxt_init));
    t_buffer *buffer = obtener_buffer(socket_cliente); // bytes del sockets

    if(buffer->size==0){
        liberar_buffer(buffer);
        free(solicitud);
        return NULL;
    }

    leer_buffer(buffer, &(solicitud->pid), sizeof(uint32_t));
    
    uint32_t longitud_path;
    leer_buffer(buffer, &longitud_path, sizeof(uint32_t));
    
    solicitud->path_intrucciones = malloc(longitud_path + 1 );

    leer_buffer(buffer, solicitud->path_intrucciones, longitud_path);
    solicitud->path_intrucciones[longitud_path] = '\0';

    uint8_t prioridad_recibida;
    leer_buffer(buffer, &prioridad_recibida, sizeof(uint8_t));
    solicitud->prioridad = prioridad_recibida;
    

    liberar_buffer(buffer);
    return solicitud;
}