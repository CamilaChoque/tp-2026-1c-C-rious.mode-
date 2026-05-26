#include "../../utils/include/serializacion.h"
#include "../../utils/include/utils.h"
#include "../include/procesos.h"
#include "../include/planificacion.h"

t_pcb* crear_proceso(uint32_t pid,uint32_t prioridad,char* path){
    t_pcb* pcb = malloc(sizeof(t_pcb));
    memset(pcb, 0, sizeof(t_pcb));
    pcb->pid = pid;
    pcb->estado = NEW;
    pcb->prioridad = prioridad;
    pcb->path_instrucciones=path;

    pthread_mutex_lock(&mtx_new);
    queue_push(cola_new,pcb); 
    pthread_mutex_unlock(&mtx_new);

    sem_post(&sem_hay_proceso_new);
    log_info(logger, "## (%u) Se crea el proceso Estado: NEW", pid);

    return pcb;
}

bool enviar_proceso_a_km(t_pcb* pcb, char* path_instrucciones){

    t_paquete* paquete = crear_paquete(OBTENER_PATH);

    uint32_t len_path = (uint32_t)(strlen(path_instrucciones)+1);
    paquete->buffer = crear_buffer((sizeof(uint32_t)*2)+len_path);

    agregar_uint32_a_buffer(paquete->buffer,(uint32_t)pcb->pid);
    agregar_string_a_buffer(paquete->buffer,(uint32_t)len_path,path_instrucciones);

    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    op_code respuesta = recibir_operacion(socket_kernel_memory);
    if (respuesta == HANDSHAKE_OK){
        log_info(logger, "Memoria confirmo proceso %u. Pasa a READY", pcb->pid);
        return true;
        //pasar_a_ready(pcb);
    }
    else {
        log_error(logger, "KM no confirmo la creacion del proceso %d", pcb->pid);
        return false;
        //pasar_a_exit(pcb,NULL, "ERROR_CREACION"); // No me convence hardcodear el motivo 
    }
}

t_cpu* despachar_proceso(t_pcb* pcb) {
    pthread_mutex_lock(&mtx_cpus);
    cpu = list_find(cpus_conectadas, esta_disponible_cpu);
    pthread_mutex_unlock(&mtx_cpus);
    if (cpu == NULL) {
        log_info(logger, "No hay CPUs disponibles, el proceso %u vuelve a Ready", pcb->pid);
        pthread_mutex_lock(&mtx_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mtx_ready);
        return NULL;
    }

    cpu->estado = OCUPADO;
    pasar_a_exec(pcb, *cpu);    
    return cpu;
}

