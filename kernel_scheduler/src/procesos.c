#include "../include/procesos.h"

t_pcb* crear_proceso(int pid, int prioridad){
    t_pcb* pcb = malloc(sizeof(t_pcb));
    memset(pcb, 0, sizeof(t_pcb)); // memset sirve para inicializar bloques de memoria en 0, en este caso lo use para llenar los registros de la pcb.
    pcb->pid = pid;
    pcb->estado = NEW;
    pcb->prioridad = prioridad;

    pthread_mutex_lock(&mtx_lista_procesos);
    list_add(lista_procesos, pcb);
    pthread_mutex_unlock(&mtx_lista_procesos);

    queue_push(cola_new,pcb);

    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", pid);

    return pcb;
}

void enviar_procesos_a_km(t_pcb* pcb, char* path_instrucciones){

    t_paquete* paquete = crear_paquete(crear_proceso);

    agregar_a_paquete(paquete, &pcb->pid, sizeof(int));
    
}
