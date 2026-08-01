
#include "../include/procesos.h"
#include "../../utils/include/serializacion.h"
#include "../include/planificacion.h"
#include "../include/comunicaciones.h"
#include "../include/evaluaciones.h"

t_pcb *crear_proceso(uint8_t prioridad, char *path)
{
    
    
    t_pcb *pcb = malloc(sizeof(t_pcb));

    if(pcb == NULL)
    {
        log_error(logger, "No se pudo asignar memoria para el PCB");
        return NULL;
    }

    memset(pcb, 0, sizeof(t_pcb));

    pthread_mutex_lock(&mtx_pid_nuevo);
    pcb->pid = pid_global++;
    pthread_mutex_unlock(&mtx_pid_nuevo);

    pcb->estado = NEW;
    pcb->prioridad_actual = prioridad;
    pcb->prioridad_original_reservada=-1;
    pcb->peticion_externa=0;
    pcb->consumiendo_io = false;
    pcb->path_instrucciones = string_duplicate(path); //duplico el valor del path por si la estructura donde esta el path se libera.
    
    pthread_mutex_init(&(pcb->mtx_pcb),NULL);

    pthread_mutex_lock(&mtx_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mtx_new);

    sem_post(&sem_hay_proceso_new);
    return pcb;
}

void enviar_proceso_a_km(t_pcb *pcb_nuevo, char *path_instrucciones)
{
    t_paquete *paquete = crear_paquete(CREAR_PROCESO);
    uint32_t len_path = (uint32_t)(strlen(path_instrucciones) + 1);
    paquete->buffer = crear_buffer((sizeof(uint32_t) * 2) + len_path);

    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pcb_nuevo->pid);
    agregar_string_a_buffer(paquete->buffer, len_path, path_instrucciones);
    
    enviar_a_memoria_protegido(paquete);
    eliminar_paquete(paquete);
}

t_cpu *despachar_proceso(t_pcb *pcb)
{
    pthread_mutex_lock(&mtx_cpus);
    t_cpu *cpu = (t_cpu *)list_find(cpus_conectadas, esta_disponible_cpu);
    int socket_cpu = cpu->socket;
    pthread_mutex_unlock(&mtx_cpus);
    if (cpu == NULL)
    {
        // pthread_mutex_lock(&mtx_ready);
        // queue_push(cola_ready, pcb);
        // pthread_mutex_unlock(&mtx_ready);  Esto lo comente porque ya no usamos una cola, entonces lo mejor es que regrese a pasar_a_ready donde 
        
        // pasar_a_ready(pcb);
        return NULL;
    }
    log_debug(logger,"El proceso despachado es:%u en cpu %d",pcb->pid,socket_cpu);
    pasar_a_exec(pcb, cpu);
    return cpu;
}


void restaurar_proceso_consumidor_de_io(t_pcb *proceso_consumidor){
        if(proceso_consumidor == NULL){
            log_warning(logger, "## Proceso finalizó IO, pero no existe (NULL)");
            return;
        }

        pthread_mutex_lock(&proceso_consumidor->mtx_pcb);
        
        uint32_t pid_aux = proceso_consumidor->pid;
        estados_t estado_aux = proceso_consumidor->estado;
        
        log_debug(logger, "A restaurar proceso %d",pid_aux);

        if(proceso_consumidor->consumiendo_io){
            proceso_consumidor->consumiendo_io = false;    
        }

        if(proceso_consumidor->h_espera != 0){
            pthread_cancel(proceso_consumidor->h_espera);
            proceso_consumidor->h_espera = 0;
        }

        if(proceso_consumidor->peticion_externa==IO_STDOUT){
            if(proceso_consumidor->contexto_io != NULL){
                t_pedido_io_stdout *pedido = (t_pedido_io_stdout *)proceso_consumidor->contexto_io;
                
                if(pedido->bytes != NULL){
                    free(pedido->bytes); // 1. Liberás el string/buffer interno
                }
            }
        }

        if(proceso_consumidor->peticion_externa != 0){
            proceso_consumidor->peticion_externa=0;
        }
        
        if(proceso_consumidor->contexto_io != NULL){
            free(proceso_consumidor->contexto_io);
            proceso_consumidor->contexto_io = NULL;
        }

        pthread_mutex_unlock(&proceso_consumidor->mtx_pcb);


        //lo pasamos a ready o susp_ready
        if(estado_aux == BLOCK){
            log_info(logger,"## (%d) Finalizó IO, pasa a READY",pid_aux);
            pasar_a_ready(proceso_consumidor);
        }else if(estado_aux == SUSP_BLOCK){ //mediano-plazo
            log_info(logger,"## (%d) Finalizó IO, pasa a SUSP-READY",pid_aux);
            pasar_a_susp_ready(proceso_consumidor);
        }
}

void liberar_procesos(void (*motivo)(void*)){
    
    
    pthread_mutex_lock(&mtx_block);
    list_clean_and_destroy_elements(l_block,motivo);
    pthread_mutex_unlock(&mtx_block);

    pthread_mutex_lock(&mtx_exec);
    list_clean_and_destroy_elements(l_exec,motivo);
    pthread_mutex_unlock(&mtx_exec);

    pthread_mutex_lock(&mtx_new);
    queue_clean_and_destroy_elements(cola_new,motivo);
    pthread_mutex_unlock(&mtx_new);

    pthread_mutex_lock(&mtx_susp_ready);
    list_clean_and_destroy_elements(l_susp_ready, motivo);
    pthread_mutex_unlock(&mtx_susp_ready);

    pthread_mutex_lock(&mtx_mutex);
    while(!list_is_empty(lista_global_mutex))
    {
        
        t_mutex *un_mutex = list_remove(lista_global_mutex,0);
        
        queue_destroy_and_destroy_elements(un_mutex->bloqueados, motivo);
        free(un_mutex->nombre);
        free(un_mutex);
    }
    pthread_mutex_unlock(&mtx_mutex);
    
    

    pthread_mutex_lock(&mtx_desalojados_corrupcion);
    queue_clean_and_destroy_elements(cola_desalojados_corrupcion,motivo);
    pthread_mutex_unlock(&mtx_desalojados_corrupcion);

    int i = 0;
    while(i < cantidad_de_colas)
    {
        pthread_mutex_lock(&mtx_colas_ready[i]);
        queue_clean_and_destroy_elements(colas_ready[i],motivo);
        pthread_mutex_unlock(&mtx_colas_ready[i]);
        queue_destroy(colas_ready[i]);
        
        //en caso de que tenga contenido
        pthread_mutex_lock(&mtx_colas_desalojados[i]);
        queue_clean_and_destroy_elements(colas_desalojados_compactacion[i],motivo);
        pthread_mutex_unlock(&mtx_colas_desalojados[i]);
        queue_destroy(colas_desalojados_compactacion[i]);

        pthread_mutex_destroy(&mtx_colas_ready[i]);
        pthread_mutex_destroy(&mtx_colas_desalojados[i]);
        i++;
    }

}

