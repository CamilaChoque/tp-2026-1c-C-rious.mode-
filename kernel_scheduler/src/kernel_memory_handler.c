
#include "../include/kernel_memory_handler.h"
#include "../include/comunicaciones.h"
#include "../include/evaluaciones.h"
#include "../include/planificacion.h"
#include "../include/procesos.h"
#include "../include/serializacion.h"

void *atender_memoria(void *arg)
{
    int socket = *(int *)arg;

    // socket_kernel_memory = socket;
    if(socket_kernel_memory != socket){
        log_debug(logger,"No se ingreso correctamente el socket kernel_memory");
        return NULL;
    }
    
    free(arg);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);
        pthread_mutex_lock(&mutex_corrupcion);
        bool estado_corrupcion = hay_corrupcion;
        pthread_mutex_unlock(&mutex_corrupcion);

        if (estado_corrupcion) {
            log_debug(logger, "Kernel en BSOD. Ignorando op_code %d de KM", cod_op);
            continue;
        }

        switch (cod_op)
        {

            case RESPUESTA_ESCRITURA_MEMORIA: // STDIN
            {
                uint32_t pid = recv_pid(socket);
                pthread_mutex_lock(&mtx_block);
                t_pcb *proceso = (t_pcb *)extraer_elemento(l_block, por_pid, &pid);
                pthread_mutex_unlock(&mtx_block);

                if(proceso  != NULL){
                log_debug(logger, "Caracteres guardados, (%d) pasará a READY/SUSP-READY...", proceso->pid);
                restaurar_proceso_consumidor_de_io(proceso);
                //sem_post(&sem_consumo_stdin); //para la compactacion
                }else{
                    log_warning(logger,"Se recibió confirmación de STDIN pero el PID %d no está bloqueado",pid);
                }
                break;
            }

            case RESPUESTA_LECTURA_MEMORIA: // del STDOUT
            {
                t_pedido_io_stdout *pedido=malloc(sizeof(t_pedido_io_stdout));
                memset(pedido, 0, sizeof(t_pedido_io_stdout));

                t_buffer* buffer = obtener_buffer(socket);
                pedido->pid=leer_uint32_de_buffer(buffer);
                uint32_t len_string;
                pedido->bytes=leer_string_de_buffer(buffer,&len_string);
                liberar_buffer(buffer);


                
                pthread_mutex_lock(&mtx_block);
                t_pcb *proceso = (t_pcb*)obtener_elemento( l_block, por_pid, &pedido->pid);
                pthread_mutex_unlock(&mtx_block);
                if(proceso != NULL)
                {
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    if (proceso->contexto_io != NULL) {
                        free(proceso->contexto_io);
                        proceso->contexto_io = NULL;
                    }
                    proceso->contexto_io = (t_pedido_io_stdout*)pedido;
                    pthread_mutex_unlock(&proceso->mtx_pcb);
                    enviar_IO(IO_STDOUT,proceso);
                } else {
                    free(pedido->bytes);
                    free(pedido);
                }
                

                break;
            }

            case PROCESO_CREADO:
            {
                uint32_t pid_recibido = recv_pid(socket);
                log_info(logger, "## (%u) Se crea el proceso - Estado: NEW", pid_recibido);
                sem_post(&sem_proceso_creado);
    
                break;
            }

            case HAY_MEMORIA:{
                evaluar_el_siguiente_desuspendido();
                break;   
            }
            
            case SOLICITUD_COMPACTACION:
            {
                uint32_t pid_recv = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_causante = obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recv);
                pthread_mutex_lock(&cpu_causante->mtx_cpu);
                if (cpu_causante != NULL) {
                    cpu_causante->causante_compactacion = true; // La aislamos
                }else{
                    log_warning(logger,"No se encontró cpu que haya ejecutado al proceso %d",pid_recv);
                }
                pthread_mutex_unlock(&cpu_causante->mtx_cpu);
                pthread_mutex_unlock(&mtx_cpus);

                //ITERAR cada cpu CONECTADA-DISPONIBLE y decirle que desaloje
                sem_wait(&sem_permitir_planificacion_LP);
                sem_wait(&sem_permitir_planificacion_CP);

                //iniciamos detencion cpu
                pthread_mutex_lock(&mtx_cpus);
                t_list *cpu_ocupadas = list_filter(cpus_conectadas,cpu_ocupada_no_causante); //filtramos cpu que estan ocupadas y que no hayan causado compactacion
                pthread_mutex_unlock(&mtx_cpus);
                if (list_size(cpu_ocupadas) == 0) { // Si no había ninguna otra CPU ejecutando nada, entonces validamos
                    /*sem_wait(&sem_consumo_stdout);
                    sem_wait(&sem_consumo_stdin);
                    log_debug(logger,"No hay ios consumiendo, validando compactación...");*/
                    enviar_KM(VALIDAR_COMPACTACION, NULL);
                } else {
                    // Si había CPUs activas, les mandamos el desalojo por red
                    //pthread_mutex_lock(&mtx_cpus);
                    list_iterate(cpu_ocupadas, enviar_desalojo_compactacion);
                    //pthread_mutex_unlock(&mtx_cpus);
                }

                list_destroy(cpu_ocupadas);
                break;
            }
            case COMPACTACION_TERMINADA:
            {
                log_info(logger,"## Fin de compactación");
                //el proceso-solicitante lo ubicamos al mismo CPU que pidió a syscall
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)list_find(cpus_conectadas,es_causante_compactacion);
                
                pthread_mutex_lock(&cpu_obtenido->mtx_cpu);
                if(cpu_obtenido!=NULL && cpu_obtenido->proceso_actual!=NULL){
                    cpu_obtenido->causante_compactacion=false;
                    pthread_mutex_unlock(&cpu_obtenido->mtx_cpu);

                    pthread_mutex_lock(&cpu_obtenido->proceso_actual->mtx_pcb);
                    uint32_t pid_aux = cpu_obtenido->proceso_actual->pid;
                    pthread_mutex_unlock(&cpu_obtenido->proceso_actual->mtx_pcb);

                    enviar_pid(cpu_obtenido,pid_aux);

                }else{
                    log_warning(logger,"Ninguna cpu está ocupado ó la cpu no posee un proceso vinculado");
                    pthread_mutex_unlock(&cpu_obtenido->mtx_cpu);
                }
                pthread_mutex_unlock(&mtx_cpus);
                sem_post(&sem_permitir_planificacion_LP);
                sem_post(&sem_permitir_planificacion_CP);

                break;
                    
            }

            case PRAY:{ //BSDO

                //detenmos a las planificaciones para un mejor trabajo y no haya solapamiento
                pthread_mutex_lock(&mutex_corrupcion);
                hay_corrupcion = true;
                pthread_mutex_unlock(&mutex_corrupcion);
                sem_wait(&sem_permitir_planificacion_LP);
                sem_wait(&sem_permitir_planificacion_CP);
                log_error(logger, "BLUE SCREEN OF DEATH procesando...");
                //iniciamos detencion cpu
                
                
                
                
                pthread_mutex_lock(&mtx_cpus);
                //list_iterate(cpus_conectadas, enviar_desalojo_corrupcion);
                list_iterate(cpus_conectadas, cancelar_quantum);
                bool no_hay_ocupados = list_all_satisfy(cpus_conectadas,esta_disponible_cpu);
                pthread_mutex_unlock(&mtx_cpus);

                if (no_hay_ocupados) { // Si no había ninguna otra CPU ejecutando nada, entonces validamos
                    log_error(logger,"Cierre forzoso por PRAY. Apagando kernel");
                    enviar_KM(FIN_BSOD,NULL);
                    liberar_procesos(fin_por_bsod);
                    config_destroy(config);
                    log_destroy(logger);
                    exit(EXIT_FAILURE); //finalizamos KS
                }else{
                    // Si había CPUs ocupadas, les mandamos el desalojo
                    pthread_mutex_lock(&mtx_cpus); //englobamos el iterate xq quiero que opere con todas las cpus bloqueando cualquier acceso de un proceso a una cpu
                    list_iterate(cpus_conectadas, enviar_desalojo_corrupcion);
                    pthread_mutex_unlock(&mtx_cpus);

                    //cancelamos el h_espera de todos los bloqueados asi no pasan a susp_ready
                    pthread_mutex_lock(&mtx_block); //englobamos el iterate xq quiero que opere con todas las cpus bloqueando cualquier acceso de un proceso a una cpu
                    list_iterate(l_block, cancelar_h_espera);
                    pthread_mutex_unlock(&mtx_block);
                    
                    //desalojamos ios para que dejen de trabajar y dejen de recibir procesos    
                    pthread_mutex_lock(&mtx_ios);
                    list_iterate(ios_conectadas, enviar_desalojo_io);
                    pthread_mutex_unlock(&mtx_ios);
                }
                /*pthread_mutex_lock(&mtx_cpus);
                t_list *cpu_ocupadas = list_filter(cpus_conectadas,esta_ocupada_cpu); //filtramos cpu que estan ocupadas y que no hayan causado compactacion
                bool no_hay_ocupados = list_size(cpu_ocupadas) == 0;
                pthread_mutex_unlock(&mtx_cpus);*/

                /*if (no_hay_ocupados) { // Si no había ninguna otra CPU ejecutando nada, entonces validamos
                    log_error(logger,"Cierre forzoso por PRAY. Apagando kernel");
                    liberar_procesos(fin_por_bsod);
                    exit(EXIT_FAILURE); //finalizamos KS
                    
                } else {
                    // Si había CPUs activas, les mandamos el desalojo por red
                    //list_iterate(cpu_ocupadas, enviar_desalojo_corrupcion);
                }*/

                //list_destroy(cpu_ocupadas);
                return NULL;
            }
            case SEGMENTO_CREADO:
            case SEGMENTO_ELIMINADO:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recibido);
                
                if(cpu_obtenido!=NULL){
                    
                    pthread_mutex_lock(&cpu_obtenido->proceso_actual->mtx_pcb);
                    uint32_t pid_aux = cpu_obtenido->proceso_actual->pid;
                    pthread_mutex_unlock(&cpu_obtenido->proceso_actual->mtx_pcb);

                    enviar_pid(cpu_obtenido,pid_aux);

                    log_debug(logger,"El pid volvio a la misma CPU(%d) a ejecutarse, el pid es: %d.",cpu_obtenido->socket,pid_recibido);
                }else{
                    log_warning(logger,"La cpu buscada no está conectada para asignar proceso %d",pid_recibido);
                }
                pthread_mutex_unlock(&mtx_cpus);
                
                break;
            }
            case DES_SUSPENSION_NEGADA:{
                uint32_t pid_recibido = recv_pid(socket);

                uint32_t *ptr_pid = malloc(sizeof(uint32_t));
                
                *ptr_pid = pid_recibido;
                pthread_mutex_lock(&mtx_los_evaluados);
                list_add(pid_susp_evaluados, ptr_pid);
                pthread_mutex_unlock(&mtx_los_evaluados);
                
                if(todavia_falta_evaluar()){
                    evaluar_el_siguiente_desuspendido(); //evalua hasta que haya alguno sino no pasa nada
                }else{
                    //si se rechazan todos
                    pthread_mutex_lock(&mtx_los_evaluados);
                    list_clean_and_destroy_elements(pid_susp_evaluados, free);
                    pthread_mutex_unlock(&mtx_los_evaluados);
                }
                break;
            }
            case DES_SUSPENSION_OK:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_susp_ready);
                t_pcb *proceso = extraer_elemento(l_susp_ready, por_pid, &pid_recibido);
                pthread_mutex_unlock(&mtx_susp_ready);
                if(proceso!=NULL){
                    pthread_mutex_lock(&proceso->mtx_pcb);
                    log_debug(logger,"Restaurar al pid %d su tiempo de suspension",proceso->pid);
                    proceso->tiempo_ingreso_suspension=0;
                    proceso->tiempo_total_suspension=0;
                    pthread_mutex_unlock(&proceso->mtx_pcb);
                    pasar_a_ready(proceso); 
                }else {
                    log_warning(logger, "Se recibio DES_SUSPENSION_OK para el PID %d pero no estaba en l_susp_ready", pid_recibido);
                }
                
                pthread_mutex_lock(&mtx_los_evaluados);
                list_clean_and_destroy_elements(pid_susp_evaluados, free);
                pthread_mutex_unlock(&mtx_los_evaluados);
                break;
            }
            case MEMORIA_INSUFICIENTE:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recibido);
                pthread_mutex_unlock(&mtx_cpus);

                if(cpu_obtenido!=NULL){

                    pthread_mutex_lock(&mtx_exec);
                    t_pcb *proceso_a_matar = (t_pcb*)extraer_elemento(l_exec,por_pid,&pid_recibido);
                    pthread_mutex_unlock(&mtx_exec);

                    if(proceso_a_matar != NULL){
                        pthread_mutex_lock(&cpu_obtenido->mtx_cpu);
                        cpu_obtenido->proceso_actual = NULL; 
                        pthread_mutex_unlock(&cpu_obtenido->mtx_cpu);
                        pasar_a_exit(proceso_a_matar,"OUT_OF_MEMORY");
                    }

                    liberar_cpu(cpu_obtenido);
                
                }else{
                    log_warning(logger,"El proceso no se encuentra en las cpus_conectadas %d",pid_recibido);
                }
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

void enviar_desalojo_io(void* arg){
    t_io *io = (t_io*)arg;
    io->proceso_actual = NULL;
    log_debug(logger, "IO %s desalojada exitosamente", cod_op_a_string(io->tipo));
    shutdown(io->socket_fd,SHUT_RDWR);
    /*free(io);
    close(io->socket_fd);*/
    
    //io->estado=OCUPADO; //primer paso para que no reciba procesos
    //if(io->proceso_actual==NULL){
      //  return; //si no tiene proceso vindulado termina aca el desalojo
    //}
    
    /*t_pcb* pcb_a_desalojar = io->proceso_actual;

    pthread_mutex_lock(&pcb_a_desalojar->mtx_pcb);
    pcb_a_desalojar->estado = EXIT;
    pthread_mutex_unlock(&pcb_a_desalojar->mtx_pcb);

    pthread_mutex_lock(&mtx_desalojados_corrupcion);
    queue_push(cola_desalojados_corrupcion, pcb_a_desalojar);
    pthread_mutex_unlock(&mtx_desalojados_corrupcion);*/

    //;
    
    
    
}
void enviar_desalojo_compactacion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;
    pthread_mutex_lock(&cpu->mtx_cpu);
    enviar_interrupcion(cpu,DESALOJAR_POR_COMPACTACION);
    pthread_mutex_unlock(&cpu->mtx_cpu);
}
void enviar_desalojo_corrupcion(void* arg){ //envia solo aquellas que tenga un proceso vinculado
    t_cpu *cpu = (t_cpu*)arg;
    
    pthread_mutex_lock(&cpu->mtx_cpu);
    log_debug(logger,"cpu desalojando el %d",cpu->socket);
    if(cpu->estado==LIBRE) // Las libres la aislamos para que no reciba más procesos teniendo o no procesos
    {
        cpu->estado = OCUPADO;
        cpu->desalojado=true;
        log_debug(logger,"cpu sin proceso desalojada %d a TRUE",cpu->socket);
    }
    pthread_mutex_unlock(&cpu->mtx_cpu);
    
    enviar_interrupcion(cpu,DESALOJAR_POR_CORRUPCION);
}


void evaluar_el_siguiente_desuspendido(){
    actualizar_times_total_procesos(); //frenamos cuanto tiempo han estado suspendidos ahora
    
    pthread_mutex_lock(&mtx_susp_ready); //bloqueo
    if(!list_is_empty(l_susp_ready)){
        
        t_list *procesos_no_evaluados = list_filter(l_susp_ready,no_fue_evaluado);

        pthread_mutex_lock(&mtx_los_evaluados);
        t_pcb* proceso_obtenido = (t_pcb*)list_get_minimum(procesos_no_evaluados,el_de_mayor_prioridad);
        pthread_mutex_unlock(&mtx_los_evaluados);
        
        //evaluamos si la prioridad de este existe repetidos
        t_list *con_misma_prioridad = filtrar_misma_prioridad(l_susp_ready,proceso_obtenido->prioridad_actual);

        if(list_size(con_misma_prioridad)>1){ //ya que si es 1, cuenta el proceso_obtenido a evaluar

            proceso_obtenido = (t_pcb*)list_get_maximum(con_misma_prioridad,max_time_suspension);
            
            //el proceso no se extrae hasta confirmar que se puede
        }
        uint32_t pid_desuspender = proceso_obtenido->pid;
        pthread_mutex_unlock(&mtx_susp_ready); //desbloqueo(1)
        enviar_KM(DES_SUSPENDER_PROCESO,&pid_desuspender); 
        
        //los elementos tienen referendica a l_susp_ready -> solo destruimos la lista y no los elementos
        list_destroy(procesos_no_evaluados);
        list_destroy(con_misma_prioridad);
    }else{
        pthread_mutex_unlock(&mtx_susp_ready); //desbloqueo(2)
    }

}

void actualizar_times_total_procesos(){ //solo sucedera en el mmento de pasar a susp-ready a ready
    uint64_t time_actual = obtener_time_actual_ms();       
    //necesario xq modifica a la lista de susp-ready, lista global 
    pthread_mutex_lock(&mtx_susp_ready);
    t_list_iterator* bloqueados = list_iterator_create(l_susp_ready);
    
    while(list_iterator_has_next(bloqueados)) {
        t_pcb* bloqueado = list_iterator_next(bloqueados);
        if(bloqueado->estado==SUSP_READY){
            bloqueado->tiempo_total_suspension = time_actual - (bloqueado->tiempo_ingreso_suspension);
            log_debug(logger,"El pid susp-ready %d tiene %ld de tiempo_total_suspension",bloqueado->pid,bloqueado->tiempo_total_suspension);
        }
    }
    list_iterator_destroy(bloqueados);
    pthread_mutex_unlock(&mtx_susp_ready);
}

bool todavia_falta_evaluar(){
    pthread_mutex_lock(&mtx_los_evaluados);
    int cant_suspendidos_evaluados = list_size(pid_susp_evaluados);
    pthread_mutex_unlock(&mtx_los_evaluados);

    pthread_mutex_lock(&mtx_susp_ready);
    int cant_suspendidos_listos = list_size(l_susp_ready);
    pthread_mutex_unlock(&mtx_susp_ready);

    return cant_suspendidos_evaluados<cant_suspendidos_listos;
}