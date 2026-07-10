
#include "../include/kernel_memory_handler.h"
#include "../include/comunicaciones.h"
#include "../include/config_kernel_scheduler.h" 
#include "../include/evaluaciones.h"
#include "../include/planificacion.h"

void *atender_memoria(void *arg)
{
    int socket = *(int *)arg;

    // socket_kernel_memory = socket;
    if(socket_kernel_memory != socket){
        log_debug(logger,"No se ingreso correctamente el socket kernel_memory");
    return;
    }
    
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
                            log_debug(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso->pid);
                        }  
                        pasar_a_ready(proceso);  
                        log_debug(logger, "## (%d) pasa a READY, caracteres guardados", proceso->pid);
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
                log_info(logger, "## (%u) Se crea el proceso - Estado: NEW", pid_recibido);

                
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
                t_cpu *cpu_causante = obtener_elemento(cpus_conectadas,por_pid_en_cpu,pid_recv);
                if (cpu_causante != NULL) {
                    cpu_causante->causante_compactacion = true; // La aislamos
                }else{
                    log_warning(logger,"No se encontró cpu que haya ejecutado al proceso %d",pid_recv);
                }
                pthread_mutex_unlock(&mtx_cpus);
                //ITERAR cada cpu CONECTADA-DISPONIBLE y decirle que desaloje
                sem_wait(&sem_permitir_planificacion_LP);
                sem_wait(&sem_permitir_planificacion_CP);
                iniciar_detencion_cpu(enviar_desalojo_compactacion);
                break;
            }
            case COMPACTACION_TERMINADA:
            {
                log_info(logger,"## Fin de compactación");
                //el proceso-solicitante lo ubicamos al mismo CPU que pidió a syscall
                pthread_mutex_lock(&mtx_cpus);
                disponibilidad estado_buscado = OCUPADO;
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,es_causante_compactacion,&estado_buscado);
                pthread_mutex_unlock(&mtx_cpus);
                if(cpu_obtenido!=NULL || cpu_obtenido->proceso_actual!=NULL){
                    cpu_obtenido->causante_compactacion=false;
                    enviar_pid(cpu_obtenido,cpu_obtenido->proceso_actual);
                }else{
                    log_warning(logger,"Ninguna cpu está ocupado ó la cpu no posee un proceso vinculado");
                }
                sem_post(&sem_permitir_planificacion_LP);
                sem_post(&sem_permitir_planificacion_CP);

                break;
                    
            }

            case PRAY:{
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
                pthread_mutex_unlock(&mtx_cpus);
                if(cpu_obtenido!=NULL){
                    enviar_pid(cpu_obtenido,cpu_obtenido->proceso_actual);
                    log_debug(logger,"El pid volvio a la misma CPU(%d) a ejecutarse, el pid es: %d.",cpu_obtenido->socket,pid_recibido);
                }else{
                    log_warning(logger,"La cpu buscada no está conectada para asignar proceso %d",pid_recibido);
                }
                
                break;
            }
            case DES_SUSPENSION_NEGADA:{
                uint32_t pid_recibido = recv_pid(socket);

                uint32_t *ptr_pid = malloc(sizeof(uint32_t));
                
                *ptr_pid = pid_recibido;
                list_add(pid_susp_evaluados, ptr_pid);

                pthread_mutex_lock(&mtx_susp_ready);
                bool todavia_falta_evaluar = list_size(pid_susp_evaluados)<list_size(l_susp_ready);
                pthread_mutex_unlock(&mtx_susp_ready);
                if(todavia_falta_evaluar){
                    evaluar_el_siguiente_desuspendido(); //evalua hasta que haya alguno sino no pasa nada
                }else{
                    //si se rechazan todos
                    list_clean_and_destroy_elements(pid_susp_evaluados, free);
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
            case MEMORIA_INSUFICIENTE:{
                uint32_t pid_recibido = recv_pid(socket);
                pthread_mutex_lock(&mtx_cpus);
                t_cpu *cpu_obtenido = (t_cpu*)obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pid_recibido);
                pthread_mutex_unlock(&mtx_cpus);
                if(cpu_obtenido!=NULL){
                    pasar_a_exit(cpu_obtenido->proceso_actual,"OUT_OF_MEMORY");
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

void enviar_desalojo_compactacion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;
    enviar_interrupcion(cpu,DESALOJAR_POR_COMPACTACION);
}
void enviar_desalojo_corrupcion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;
    enviar_interrupcion(cpu,DESALOJAR_POR_CORRUPCION);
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

void iniciar_detencion_cpu(void (*operacion)(void*)){
    pthread_mutex_lock(&mtx_cpus);
    t_list *cpu_ocupadas = list_filter(cpus_conectadas,cpu_ocupada_no_causante); //filtramos cpu que estan ocupadas y que no hayan causado compactacion
    
    if (list_size(cpu_ocupadas) == 0) { // Si no había ninguna otra CPU ejecutando nada, entonces validamos
        enviar_KM(VALIDAR_COMPACTACION, NULL);
    } else {
        // Si había CPUs activas, les mandamos el desalojo por red
        list_iterate(cpu_ocupadas, operacion);
    }

    list_destroy(cpu_ocupadas);
    
}

void evaluar_el_siguiente_desuspendido(){
    actualizar_times_total_procesos(); //frenamos cuanto tiempo han estado suspendidos ahora
    if(!list_is_empty(l_susp_ready)){
        pthread_mutex_lock(&mtx_susp_ready);
        t_list *procesos_no_evaluados = list_filter(l_susp_ready,no_fue_evaluado);


        t_pcb* proceso_obtenido = (t_pcb*)list_get_minimum(procesos_no_evaluados,mayor_prioridad);
        //evaluamos si la prioridad de este existe repetidos
        t_list *con_misma_prioridad = filtrar_misma_prioridad(l_susp_ready,proceso_obtenido->prioridad_actual);

        if(list_size(con_misma_prioridad)>1){ //ya que si es 1, cuenta el proceso_obtenido a evaluar

            proceso_obtenido = (t_pcb*)list_get_minimum(con_misma_prioridad,min_time_suspension);
            //el proceso no se extrae hasta confirmar que se puede
        }
        pthread_mutex_unlock(&mtx_susp_ready);
        enviar_KM(DES_SUSPENDER_PROCESO,&(proceso_obtenido->pid)); 
        //los elementos tienen referendica a l_susp_ready -> solo destruimos la lista y no los elementos
        list_destroy(procesos_no_evaluados);
        list_destroy(con_misma_prioridad);
    }

}

void actualizar_times_total_procesos(){
    uint64_t time_actual = obtener_time_actual_ms();       
    //necesario xq modifica a la lista de bloqueos, lista global 
    pthread_mutex_lock(&mtx_block);
    t_list_iterator* bloqueados = list_iterator_create(l_block);
    
    while(list_iterator_has_next(bloqueados)) {
        t_pcb* bloqueado = list_iterator_next(bloqueados);
        if(bloqueado->estado==SUSP_BLOCK){
            bloqueado->tiempo_total_suspension = time_actual - (bloqueado->tiempo_ingreso_suspension);
            log_debug(logger,"El pid susp-ready %d tiene %d de tiempo_total_suspension",bloqueado->pid,bloqueado->tiempo_total_suspension);
        }
    }
    list_iterator_destroy(bloqueados);
    pthread_mutex_unlock(&mtx_block);
}

uint64_t obtener_time_actual_ms(){
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC,&time);
    return (uint64_t)(time.tv_sec * 1000) + (uint64_t)(time.tv_nsec / 1000000);
}