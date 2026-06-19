#include "../../utils/include/serializacion.h"
#include "../../utils/include/utils.h"
#include "../include/procesos.h"
#include "../include/planificacion.h"

t_pcb *crear_proceso(uint32_t prioridad, char *path)
{
    /*no recibimos el pid por parametro xq estamos en un sistema donde hay mas de una cpu y si ambas crean proceso - */
    
    t_pcb *pcb = malloc(sizeof(t_pcb));
    memset(pcb, 0, sizeof(t_pcb));
    pthread_mutex_lock(&mtx_pid_nuevo);
    //pcb->pid = pid; 
    pcb->pid = pid_global++;
    pthread_mutex_unlock(&mtx_pid_nuevo);
    pcb->estado = NEW;
    pcb->prioridad_actual = prioridad;
    pcb->prioridad_original_reservada=-1;
    pcb->path_instrucciones = string_duplicate(path); //duplico el valor del path por si la estructura donde esta el path se libera.
    
    pthread_mutex_lock(&mtx_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mtx_new);

    sem_post(&sem_hay_proceso_new);
    log_info(logger, "## (%u) Se crea el proceso Estado: NEW", pcb->pid);

    return pcb;
}

op_code enviar_proceso_a_km(t_pcb *pcb, char *path_instrucciones)
{
    t_paquete *paquete = crear_paquete(OBTENER_PATH);
    uint32_t len_path = (uint32_t)(strlen(path_instrucciones) + 1);
    paquete->buffer = crear_buffer((sizeof(uint32_t) * 2) + len_path);

    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pcb->pid);
    agregar_string_a_buffer(paquete->buffer, len_path, path_instrucciones);

    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    // op_code respuesta_km = recibir_operacion(socket_kernel_memory);

    sem_wait(&sem_proceso_creado);
    op_code respuesta_km = PROCESO_CREADO;
    return respuesta_km;
}

t_cpu *despachar_proceso(t_pcb *pcb)
{
    pthread_mutex_lock(&mtx_cpus);
    t_cpu *cpu = (t_cpu *)list_find(cpus_conectadas, esta_disponible_cpu);
    pthread_mutex_unlock(&mtx_cpus);
    if (cpu == NULL)
    {
        log_info(logger, "No hay CPUs disponibles, el proceso %u vuelve a Ready", pcb->pid);
        // pthread_mutex_lock(&mtx_ready);
        // queue_push(cola_ready, pcb);
        // pthread_mutex_unlock(&mtx_ready);  Esto lo comente porque ya no usamos una cola, entonces lo mejor es que regrese a pasar_a_ready donde 
        
        pasar_a_ready(pcb);
        return NULL;
    }
    cpu->estado = OCUPADO;
    pasar_a_exec(pcb, cpu);
    return cpu;
}

