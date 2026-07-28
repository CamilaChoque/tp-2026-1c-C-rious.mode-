#include "../include/cpu_handler.h"
#include "../include/planificacion.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"
#include "../include/serializacion.h"
#include "../include/conectividad.h"

void *atender_cpu(void *arg)
{
    
    int socket = *(int *)arg;
    free(arg);

    pthread_mutex_lock(&mtx_cpus);
    t_cpu *cpu_actual = (t_cpu *)obtener_elemento(cpus_conectadas, por_cpu, &socket);
    pthread_mutex_unlock(&mtx_cpus);
    
    log_debug(logger, "Se conecto cpu al kernel en socket %d", socket);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);
        log_debug(logger,"opcode recibido: %d",cod_op);
        if(cod_op==HANDSHAKE_ERROR || cod_op==-1) break;
        //uint32_t pid_recibido = recv_pid(socket);
        //t_pcb* proceso_elegido = obtener_elemento(l_exec,por_pid,pid_recibido);
        /*pthread_mutex_lock(&mutex_corrupcion);
        if(hay_corrupcion){
        //pthread_mutex_unlock(&mutex_corrupcion);
            if(cod_op == PROCESO_DESALOJADO_CORRUPCION)
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso!=NULL){
                    proceso->estado=EXIT;
                    pthread_mutex_lock(&mtx_desalojados_corrupcion);
                    queue_push(cola_desalojados_corrupcion,proceso);
                    pthread_mutex_unlock(&mtx_desalojados_corrupcion);
                }
                designar_como_desalojada(cpu_actual);

                //se hace aqui por la cpu constantemente ira mandandonos este opcode y es la manera de poder analizar si se estan desalojando todas. NO analizamos esto en PRAY xq solo recibimos el mensaje una vez
                pthread_mutex_lock(&mtx_cpus);
                int estan_desalojadas = list_count_satisfying(cpus_conectadas,esta_ocupada_cpu);
                int cpus_totales = list_size(cpus_conectadas);
                pthread_mutex_unlock(&mtx_cpus);
                log_debug(logger,"Desalojados %d de %d",estan_desalojadas,cpus_totales);
                if( estan_desalojadas == cpus_totales){
                    liberar_procesos(fin_por_bsod);
                    config_destroy(config);
                    log_destroy(logger);
                    exit(EXIT_FAILURE); //finalizamos KS
                }
                return NULL;
            }
            else {continue;}
        
        }
        pthread_mutex_unlock(&mutex_corrupcion);*/
        switch (cod_op)
        {

            case SYSCALL_MUTEX_CREATE:
            {
                //no desvinculamos al proceso porque luego el proceso-solicitante debe volver a la CPU + CPU se mantiene como 'ocupado'
                t_pcb* proceso_vuelve_exec = atender_syscall_mutex(mutex_create, cpu_actual, cod_op);
                if (proceso_vuelve_exec != NULL) {
                    pthread_mutex_lock(&proceso_vuelve_exec->mtx_pcb);
                    uint32_t pid_aux = proceso_vuelve_exec->pid;
                    pthread_mutex_unlock(&proceso_vuelve_exec->mtx_pcb);
                    enviar_pid(cpu_actual, pid_aux);   
                }
                break;
                
            }
            case SYSCALL_MUTEX_UNLOCK: 
            {
                //no desvinculamos al proceso porque luego el proceso-solicitante debe volver a la CPU + CPU se mantiene como 'ocupado'
                
                t_pcb* proceso_vuelve_exec = atender_syscall_mutex(mutex_unlock, cpu_actual, cod_op);
                if (proceso_vuelve_exec != NULL) {
                    pthread_mutex_lock(&proceso_vuelve_exec->mtx_pcb);
                    uint32_t pid_aux = proceso_vuelve_exec->pid;
                    pthread_mutex_unlock(&proceso_vuelve_exec->mtx_pcb);      
                    enviar_pid(cpu_actual,pid_aux);                 
                }
                break;
            }
            case SYSCALL_MUTEX_LOCK:
            {
                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                t_mutex *contexto = recv_contexto_mutex(socket);

                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    return false;
                }
                
                liberar_cpu(cpu_actual);

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso_obtenido = (t_pcb*)extraer_elemento(l_exec, por_pid, &contexto->proceso_actual->pid);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso_obtenido!=NULL){
                    pthread_mutex_lock(&proceso_obtenido->mtx_pcb);
                    log_info(logger, "##(%d) - Solicitó syscall: %s", proceso_obtenido->pid, cod_op_a_string(cod_op));
                    pthread_mutex_unlock(&proceso_obtenido->mtx_pcb);

                    free(contexto->proceso_actual); 
                    contexto->proceso_actual = proceso_obtenido;
                    mutex_lock(contexto);
                }else {
                    log_warning(logger, "El PID %d solicitó LOCK pero no se encuentra en l_exec (posible desalojo)", contexto->proceso_actual->pid);
                    free(contexto->proceso_actual);
                    free(contexto->nombre);
                    free(contexto);
                }
                
                break;
            }
            case SYSCALL_MEM_ALLOC:
            {   
                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                disponibilidad estado_cpu = cpu_actual->estado; 
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);
                log_debug(logger,"la CPU : %d pidio syscall MEM_ALLOC, su estado es: %d",socket,estado_cpu);

                t_cxt_memoria *contexto = recv_cxt_mem_alloc(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                //no desvinculamos al proceso porque luego el proceso-solicitante debe volver a la CPU + CPU se mantiene como 'ocupado'
                enviar_KM(CREAR_SEGMENTO, contexto);
                log_info(logger, "##(%d) - Solicitó syscall: %s", contexto->pid, cod_op_a_string(cod_op));
                free(contexto);
                break;
            }

            case SYSCALL_MEM_FREE:
            {
                t_cxt_memoria *contexto = recv_cxt_mem_free(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    break;
                }
                log_info(logger, "##(%d) - Solicitó syscall: %s", contexto->pid, cod_op_a_string(cod_op));
                enviar_KM(ELIMINAR_SEGMENTO, contexto);
                free(contexto);
                break;
            }

            case SYSCALL_IO_SLEEP:
            {
                t_cxt_sleep *contexto = recv_contexto_sleep(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);


                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &(contexto->pid));
                pthread_mutex_unlock(&mtx_exec);

                if(proceso!=NULL){
                    
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    proceso->peticion_externa = IO_SLEEP;
                    
                    //por si el proceso no tiene el contexto vacío
                    if(proceso->contexto_io!=NULL){
                        t_cxt_sleep *contexto_a_liberar = proceso->contexto_io;
                        free(contexto_a_liberar);
                        proceso->contexto_io=NULL;
                    }
                    proceso->contexto_io = contexto;
                    log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));
                    pthread_mutex_unlock(&proceso->mtx_pcb);

                    enviar_IO(IO_SLEEP, proceso);
                    pasar_a_block(proceso);
                }else{
                    log_warning(logger,"%s : El proceso solicitante no se encuentra en la lista",cod_op_a_string(cod_op));
                    free(contexto);
                }
                
                liberar_cpu(cpu_actual);
                //free(contexto); 
                break;
            }

            case SYSCALL_IO_STDIN:
            {   
                t_cxt_std *contexto = recv_contexto_std(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &(contexto->pid));
                pthread_mutex_unlock(&mtx_exec);

                if(proceso!=NULL){
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    proceso->peticion_externa = IO_STDIN;
                    
                    if(proceso->contexto_io!=NULL){
                        t_cxt_std *contexto_a_liberar = proceso->contexto_io;
                        free(contexto_a_liberar);
                        proceso->contexto_io=NULL;
                    }
                    proceso->contexto_io = contexto;

                    log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));
                    pthread_mutex_unlock(&proceso->mtx_pcb);
                    
                    enviar_IO(IO_STDIN,proceso);
                    pasar_a_block(proceso);
                }else{
                    log_warning(logger,"%s : El proceso solicitante no se encuentra en la lista",cod_op_a_string(cod_op));
                    free(contexto);
                }
                
                liberar_cpu(cpu_actual);
                
                //free(contexto); //critico
                break;
        }

            case SYSCALL_IO_STDOUT:
            {   
                t_cxt_std *contexto = recv_contexto_std(socket);
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);
                
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &(contexto->pid));
                pthread_mutex_unlock(&mtx_exec);

                if(proceso != NULL)
                {
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    proceso->peticion_externa = IO_STDOUT;
                    
                    if(proceso->contexto_io!=NULL){
                        t_cxt_std *contexto_a_liberar = proceso->contexto_io;
                        free(contexto_a_liberar);
                        proceso->contexto_io=NULL;
                    }
                    proceso->contexto_io = contexto;

                    log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));
                    pthread_mutex_unlock(&proceso->mtx_pcb);
                    enviar_KM(SYSCALL_STDOUT,contexto);
                    pasar_a_block(proceso);
                    // free(contexto); no se debe liberar con un free, va a crashear, es mejor dejarlo asi
                }

                liberar_cpu(cpu_actual);
                //free(contexto); //critico
                break;
            }
            case SYSCALL_INIT_PROC: //iniciar proceso pero no significa que el proceso actual termine
            {
                t_cxt_init *contexto = recv_contexto_init(socket);
                
                if(contexto==NULL){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }
                
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &(contexto->pid_solicitante));
                pthread_mutex_unlock(&mtx_exec);

                if(proceso!=NULL){
                    log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

                    crear_proceso(contexto->prioridad_nuevo_proc, contexto->path_intrucciones);
                    
                    
                    pasar_a_ready(proceso);
                    
                    log_debug(logger,"proceso solicitante %d se vuelve a ready para ser atendido",contexto->pid_solicitante);    
                    
                    if (contexto->path_intrucciones != NULL) free(contexto->path_intrucciones);
                    free(contexto);
                }else{
                    log_warning(logger,"%s : El proceso solicitante no se encuentra en la lista",cod_op_a_string(cod_op));
                }
                liberar_cpu(cpu_actual);
                
                break;
            }
            case SYSCALL_EXIT:
            {

                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }
                
                log_info(logger, "##(%d) - Solicitó syscall: %s", pid_buscado, cod_op_a_string(cod_op));
                
                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                //debe estar en exec porque se supone que trabaja con la CPU
                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if (proceso != NULL) 
                {
                    pthread_mutex_lock(&cpu_actual->mtx_cpu);
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&cpu_actual->mtx_cpu);
                    
                    pasar_a_exit(proceso, "SUCCESS");
                }else{
                    log_warning(logger, "No se encontro el PID %d en l_exec", pid_buscado);
                }
                
                liberar_cpu(cpu_actual);
                break;
            }

            case PROCESO_DESALOJADO_FIN_QUANTUM:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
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
                liberar_cpu(cpu_actual);    
                break;
            }
            
            case PROCESO_DESALOJADO_PRIORIDAD:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado == -1){
                    log_warning(logger,"Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                break;
                }

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec,por_pid,&pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso != NULL)
                {
                    log_debug(logger,"## (%u) Vuelve a READY por desalojo de prioridad",proceso->pid);
                    pasar_a_ready(proceso);
                }
                else
                {
                    log_warning(logger, "No se encontro el PID %d en l_exec durante el desalojo por prioridad",pid_buscado);
                }

                liberar_cpu(cpu_actual);
                break;
            }

            case PROCESO_DESALOJADO_COMPACTACION:
            {
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso != NULL)
                {   
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    cambiar_estado(proceso,READY); //Aca hacemos un pasar_a_ready pero reducido, excepcional para ingresar a las colas auxiliares, tambien podria modularizarlo, pero como solo se usa aca, lo escribi directamente
                    pthread_mutex_unlock(&proceso->mtx_pcb);

                    int i = proceso->prioridad_actual;

                    pthread_mutex_lock(&mtx_colas_desalojados[i]);
                    queue_push(colas_desalojados_compactacion[i],proceso);
                    pthread_mutex_unlock(&mtx_colas_desalojados[i]);
                
                    log_debug(logger, "## (%d) Pasa a la cola auxiliar READY por compactacion",proceso->pid);
                    sem_post(&sem_hay_proceso_ready);   // Este mutex es para que responda al sem_wait dentro del planificador_corto_plazo 
                }

                liberar_cpu(cpu_actual);

                pthread_mutex_lock(&mtx_cpus);
                int estan_libres = list_count_satisfying(cpus_conectadas,esta_disponible_cpu);
                int cpus_totales = list_size(cpus_conectadas);
                pthread_mutex_unlock(&mtx_cpus);
            
                if( estan_libres == (cpus_totales-1)){ //menos uno xq no estamos contando a la CPU que marca como OCUPADO que del proceso-solicitante
                    /*sem_wait(&sem_consumo_stdout);
                    sem_wait(&sem_consumo_stdin);
                    log_debug(logger,"No hay ios consumiendo, validando compactación...");*/
                    enviar_KM(VALIDAR_COMPACTACION,NULL);
                }
                
                break;
            }
            case PROCESO_DESALOJADO_CORRUPCION: //BSDO
            {
                log_debug(logger,"mensaje de corrupcion de cpu recibido");
                uint32_t pid_buscado = recv_pid(socket);
                if(pid_buscado==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }
                
                pthread_mutex_lock(&cpu_actual->mtx_cpu);
                cancelar_quantum(cpu_actual);
                pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_exec);

                if(proceso!=NULL){
                    proceso->estado=EXIT;
                    pthread_mutex_lock(&mtx_desalojados_corrupcion);
                    queue_push(cola_desalojados_corrupcion,proceso);
                    pthread_mutex_unlock(&mtx_desalojados_corrupcion);
                }
                designar_como_desalojada(cpu_actual);

                //se hace aqui por la cpu constantemente ira mandandonos este opcode y es la manera de poder analizar si se estan desalojando todas. NO analizamos esto en PRAY xq solo recibimos el mensaje una vez
                pthread_mutex_lock(&mtx_cpus);
                int estan_desalojadas = list_count_satisfying(cpus_conectadas,esta_ocupada_cpu);
                int cpus_totales = list_size(cpus_conectadas);
                pthread_mutex_unlock(&mtx_cpus);
                log_debug(logger,"Desalojados %d de %d",estan_desalojadas,cpus_totales);
                if( estan_desalojadas == cpus_totales){
                    liberar_procesos(fin_por_bsod);
                    config_destroy(config);
                    log_destroy(logger);
                    exit(EXIT_FAILURE); //finalizamos KS
                }
                break;
            }
            case SEGMENTATION_FAULT:
            {
                
                uint32_t pid_recibido = recv_pid(socket);
                if(pid_recibido==-1){
                    log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
                    liberar_cpu(cpu_actual);
                    break;
                }

                pthread_mutex_lock(&mtx_exec);
                t_pcb *proceso = (t_pcb*)extraer_elemento(l_exec,por_pid,&pid_recibido);
                pthread_mutex_unlock(&mtx_exec);
                
                if( proceso != NULL)
                {
                    pthread_mutex_lock(&cpu_actual->mtx_cpu);
                    cpu_actual->proceso_actual = NULL;
                    pthread_mutex_unlock(&cpu_actual->mtx_cpu);

                    pasar_a_exit(proceso,"SEGMENTATION_FAULT");
                }
                else
                {
                    log_warning(logger, "No se encontro el PID %d en l_exec ante SEGMENTATION_FAULT",pid_recibido);
                }
                liberar_cpu(cpu_actual);
                break;
            }
            default:
            {
                log_error(logger, "Operacion desconocida desde CPU socket %d y op_code %d", socket,cod_op);
                break;
            }
            
        }
    }
    
    
    //preparamos datos para liberarlo
    // t_pcb *proceso_afectado=NULL;
    pthread_mutex_lock(&cpu_actual->mtx_cpu);
    bool cpu_con_proc_asignado = cpu_actual->proceso_actual != NULL;
    uint32_t pid_afectado = 0;

    if(cpu_con_proc_asignado){ //Es un CPU que se esta desconectando teniendo un proceso asignado
        pid_afectado = cpu_actual->proceso_actual->pid;
        cpu_actual->proceso_actual = NULL;
    }
    pthread_mutex_unlock(&cpu_actual->mtx_cpu);
    
    if(cpu_con_proc_asignado){   
        
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_afectado= extraer_elemento(l_exec,por_pid,&pid_afectado);
        pthread_mutex_unlock(&mtx_exec);

        if(proceso_afectado != NULL){
            pasar_a_exit(proceso_afectado,"desconexión de cpu");
        }
        
    }else{ // Se desconectó una CPU estando libre
        // pthread_mutex_unlock(&cpu_actual->mtx_cpu);
        // Como esa CPU ya no debe existir --> decrementamos el semáforo de disponibles para el planif de corto plazo
        sem_wait(&sem_hay_cpus_libre);
    }

    pthread_mutex_lock(&mtx_cpus);
    t_cpu* cpu_desconectada= extraer_elemento(cpus_conectadas,por_cpu,cpu_actual);
    pthread_mutex_unlock(&mtx_cpus);

    if(cpu_desconectada!=NULL){
        cerrar_socket_cpu(cpu_desconectada);
        destruir_cpu_particular(cpu_desconectada);
    }else{
        log_warning(logger,"La cpu %d no existe en la lista para liberarla",socket);
    }
    return NULL;
}



t_cxt_std *recv_contexto_std(int socket_cliente)
{
    t_cxt_std *solicitud = malloc(sizeof(t_cxt_std));
    memset(solicitud, 0, sizeof(t_cxt_std));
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
    memset(solicitud, 0, sizeof(t_cxt_sleep));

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
    memset(solicitud, 0, sizeof(t_mutex));
    
    solicitud->proceso_actual = malloc(sizeof(t_pcb));
    memset(solicitud->proceso_actual, 0, sizeof(t_pcb));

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
    memset(solicitud, 0, sizeof(t_cxt_memoria));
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
    memset(solicitud, 0, sizeof(t_cxt_memoria));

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
    memset(solicitud, 0, sizeof(t_cxt_init));
    t_buffer *buffer = obtener_buffer(socket_cliente); // bytes del sockets

    if(buffer->size==0){
        liberar_buffer(buffer);
        free(solicitud);
        return NULL;
    }

    leer_buffer(buffer, &(solicitud->pid_solicitante), sizeof(uint32_t));
    
    uint32_t longitud_path;
    leer_buffer(buffer, &longitud_path, sizeof(uint32_t));
    
    solicitud->path_intrucciones = malloc(longitud_path + 1 );

    leer_buffer(buffer, solicitud->path_intrucciones, longitud_path);
    solicitud->path_intrucciones[longitud_path] = '\0';

    uint8_t prioridad_recibida;
    leer_buffer(buffer, &prioridad_recibida, sizeof(uint8_t));
    solicitud->prioridad_nuevo_proc = prioridad_recibida;
    

    liberar_buffer(buffer);
    return solicitud;
}

t_pcb *atender_syscall_mutex(void(*aplicar_mutex)(t_mutex*),t_cpu *cpu_actual,op_code operacion_pedida){
     pthread_mutex_lock(&cpu_actual->mtx_cpu);
     int socket_cpu = cpu_actual->socket;
     pthread_mutex_unlock(&cpu_actual->mtx_cpu);

     t_mutex *contexto = recv_contexto_mutex(socket_cpu);

    if(contexto==NULL){
        log_warning(logger, "Error al recibir el pedido o CPU se desconectó");
        return NULL;
    }

    pthread_mutex_lock(&mtx_exec);
    t_pcb *proceso_obtenido = (t_pcb*)obtener_elemento(l_exec, por_pid, &contexto->proceso_actual->pid);
    pthread_mutex_unlock(&mtx_exec);
    
    pthread_mutex_lock(&cpu_actual->mtx_cpu);
    bool cpu_coincide = (cpu_actual->proceso_actual == proceso_obtenido);
    pthread_mutex_unlock(&cpu_actual->mtx_cpu);

    if(proceso_obtenido!=NULL && cpu_coincide){
        pthread_mutex_lock(&proceso_obtenido->mtx_pcb);
        log_info(logger, "##(%d) - Solicitó syscall: %s", proceso_obtenido->pid, cod_op_a_string(operacion_pedida));
        pthread_mutex_unlock(&proceso_obtenido->mtx_pcb);

        free(contexto->proceso_actual); 
        contexto->proceso_actual = proceso_obtenido;
        aplicar_mutex(contexto);
        return proceso_obtenido;
    }else {
        log_warning(logger, "El PID %d solicitó LOCK pero no se encuentra en l_exec (posible desalojo)", contexto->proceso_actual->pid);
        free(contexto->proceso_actual);
        free(contexto->nombre);
        free(contexto);
        return NULL;
    }
}