#include "../include/procesos.h"




t_pcb* crear_proceso(int pid, int prioridad){
    t_pcb* pcb = malloc(sizeof(t_pcb));
    memset(pcb, 0, sizeof(t_pcb)); // memset sirve para inicializar bloques de memoria en 0, en este caso lo use para llenar los registros de la pcb.
    pcb->pid = pid;
    pcb->estado = NEW;
    pcb->prioridad = prioridad;

    pthread_mutex_lock(&mtx_lista_procesos);
    list_add(lista_procesos, pcb); // Esta funcion de enlista un elemento y lo coloca ultimo
    pthread_mutex_unlock(&mtx_lista_procesos);

    pthread_mutex_lock(&mtx_new);
    queue_push(cola_new,pcb); // Aca no se si colocar los mutex para no generar una race condition, repensar la logica de aca.
    pthread_mutex_unlock(&mtx_new);


    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", pid);

    return pcb;
}

void enviar_proceso_a_km(t_pcb* pcb, char* path_instrucciones){

    t_paquete* paquete = crear_paquete(NUEVO_PROCESO);

    agregar_a_paquete(paquete, &pcb->pid, sizeof(int)); 
    agregar_a_paquete(paquete, path_instrucciones, strlen(path_instrucciones) + 1); // Creo que esto funciona, chequear

    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    op_code respuesta = recibir_operacion(socket_kernel_memory);
    if (respuesta != HANDSHAKE_OK){
        log_error(logger, "KM no confirmo la creacion del proceso %d", pcb->pid);
        exit(EXIT_FAILURE);
    }
    pasar_a_ready(pcb);
    ejecutar_proceso();
}

