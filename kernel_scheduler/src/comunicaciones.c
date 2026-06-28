#include "../include/comunicaciones.h"
#include "../include/planificacion.h"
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
                if (proceso != NULL)
                {
                    pasar_a_exit(proceso, cpu_actual, "SUCCESS");
                }
                else
                {
                    log_warning(logger, "No se encontro el PID %d en l_exec", pid_buscado);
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

void *atender_memoria(void *arg)
{
    int socket = *(int *)arg;
    socket_kernel_memory = socket;
    free(arg);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);

        switch (cod_op)
        {

            case RESPUESTA_LECTURA_MEMORIA: // STDIN
            {
                uint32_t pid = recv_pid(socket);
                t_pcb *proceso = (t_pcb *)extraer_elemento(l_block, por_pid, &pid);

                if (proceso != NULL)
                {
                    if(proceso->estado==BLOCK)
                    {
                        if(proceso->h_espera != 0)
                        {
                            pthread_cancel(proceso->h_espera);
                            log_info(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso->pid);
                        }  
                        pasar_a_ready(proceso);  
                        log_info(logger, "## (%d) pasa a READY, caracteres guardados", proceso->pid);
                    }
                    else if(proceso->estado==SUSP_BLOCK)
                    { //mediano-plazo
                        pasar_a_susp_ready(proceso);
                        log_info(logger, "## (%d) pasa a SUSP-READY, caracteres guardados", proceso->pid);
                    }
                
                    
                }
                else
                {
                    log_warning(logger, "## (%d) Finalizó IO-STDIN, pero no existe. No pasa a READY", pid);
                }
                break;
            }

            case RESPUESTA_ESCRITURA_MEMORIA: // del STDOUT
            {
                t_pedido_io_stdout *pedido=malloc(sizeof(t_pedido_io_stdout));
                pedido->pid=recv_pid(socket);
                pedido->bytes=recv_string(socket);
                
                pthread_mutex_lock(&mtx_block);
                t_pcb *proceso = (t_pcb*)obtener_elemento( l_block, por_pid, &pedido->pid);
                pthread_mutex_unlock(&mtx_block);
                if(proceso != NULL)
                {
                    proceso->contexto_io = (t_pedido_io_stdout*)pedido;
                    enviar_IO(IO_STDOUT,proceso);
                } else {
                    free(pedido);
                }
                

                break;
            }

            case PROCESO_CREADO:
            {
                sem_post(&sem_proceso_creado);
                uint32_t pid_recibido = recv_pid(socket);
                log_info(logger, "## (%u) Se crea el proceso Estado: NEW", pid_recibido);

                
                break;
            }

            case HAY_MEMORIA:{
                evaluar_el_siguiente_desuspendido();
                break;   
            }
            
            case SOLICITUD_COMPACTACION:
            {
                //ITERAR cada cpu CONECTADA-DISPONIBLE y decirle que desaloje
                sem_wait(&sem_permitir_planificacion_LP);
                sem_wait(&sem_permitir_planificacion_CP);
                iniciar_detencion_cpu(enviar_desalojo_compactacion);
            }
            case COMPACTACION_TERMINADA:
            {
                //el proceso-solicitante lo ubicamos al mismo CPU que pidió a syscall
                pthread_mutex_lock(&mtx_cpus);
                disponibilidad estado_buscado = OCUPADO;
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_estado_en_cpu,&estado_buscado);
                pthread_mutex_lock(&mtx_cpus);
                if(cpu_obtenido!=NULL || cpu_obtenido->proceso_actual!=NULL){
                    pasar_a_exec(cpu_obtenido->proceso_actual,cpu_obtenido);
                }else{
                    log_warning(logger,"Ninguna cpu está ocupado ó la cpu no posee un proceso vinculado");
                }
                sem_post(&sem_permitir_planificacion_LP);
                sem_post(&sem_permitir_planificacion_CP);

                break;
                    
            }

            case BLUE_SCREEN_OF_DEATH:{
                finalizar_procesos();
                config_destroy(config);
                log_destroy(logger);
                exit(EXIT_FAILURE); //finalizamos KS
            }
            case SEGMENTO_CREADO:
            case SEGMENTO_ELIMINADO:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recibido);
                pthread_mutex_lock(&mtx_cpus);
                pasar_a_exec(cpu_obtenido->proceso_actual,cpu_obtenido);
                break;
            }
            case DES_SUSPENSION_NEGADA:{
                uint32_t pid_recibido = recv_pid(socket);

                uint32_t *ptr_pid = malloc(sizeof(uint32_t));
                
                *ptr_pid = pid_recibido;
                list_add(pid_susp_evaluados, ptr_pid);
                if(list_size(pid_susp_evaluados)<list_size(l_susp_ready)){
                    evaluar_el_siguiente_desuspendido(); //evalua hasta que haya alguno sino no pasa nada
                }
                break;
            }
            case DES_SUSPENSION_OK:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_susp_ready);
                t_pcb *proceso = extraer_elemento(l_susp_ready, por_pid, &pid_recibido);
                pthread_mutex_unlock(&mtx_susp_ready);
                pasar_a_ready(proceso); 
                list_clean_and_destroy_elements(pid_susp_evaluados, free);
                break;
            }

            case SEGMENTATION_FAULT:
            case MEMORIA_INSUFICIENTE:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recibido);
                pthread_mutex_lock(&mtx_cpus);
                pasar_a_exit(cpu_obtenido->proceso_actual,cpu_obtenido,"OUT_OF_MEMORY");
                break;
            }
            default:
            {
                log_warning(logger, "Kernel Memory ha enviado algo erroneo %d.", cod_op);
                return NULL;
            }
                
        }
    }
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
void enviar_KM(op_code operacion, void *arg)
{
    t_paquete *paquete = NULL;
    switch (operacion)
    {
        case CREAR_SEGMENTO:
        
        case ELIMINAR_SEGMENTO:{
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
            paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(0);
            log_info(logger,"Enviado a KM VALIDAR_COMPACTACION");
            break;
        }
        default: {
            log_warning(logger,"Operacion inexistente");
            break;
        }
    }

        if (paquete != NULL)
        {
            enviar_paquete(paquete, socket_kernel_memory);
            eliminar_paquete(paquete);
        }
}

void enviar_IO(op_code operacion, t_pcb* proceso)
{
    pthread_mutex_lock(&mtx_ios);           

    t_io *io_indicada = (t_io*)obtener_elemento( ios_conectadas, por_io_id, &operacion); //mal: debe evaluar si la IO pedida de los 3 esta disponible o no
                            
    pthread_mutex_unlock(&mtx_ios);

    if (io_indicada != NULL)
    {
        io_indicada->proceso_actual = proceso;
        io_indicada->estado = OCUPADO;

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
        enviar_paquete(paquete, io_indicada->socket_fd);
        eliminar_paquete(paquete);
    }
    else
    {
        log_info(logger, "no hay IO's disponibles para enviar mensaje");
        return;
    }
}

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

void evaluar_el_siguiente_desuspendido(){
    pthread_mutex_lock(&mtx_susp_ready);
    t_list *procesos_no_evaluados = list_filter(l_susp_ready,no_fue_evaluado);
    t_pcb* proceso_obtenido = (t_pcb*)list_get_minimum(procesos_no_evaluados,mayor_prioridad);
    pthread_mutex_lock(&mtx_susp_ready);
    //evaluamos si la prioridad de este existe repetidos
    t_list *con_misma_prioridad = filtrar_misma_prioridad(l_susp_ready,proceso_obtenido->prioridad_actual);

    if(list_size(con_misma_prioridad)!=1){ //ya que si es 1, cuenta el proceso_obtenido a evaluar
        proceso_obtenido = (t_pcb*)list_get_minimum(con_misma_prioridad,min_time_suspension);
        //el proceso no se extrae hasta confirmar que se puede
    }

    enviar_KM(DES_SUSPENDER_PROCESO,&(proceso_obtenido->pid)); 
}