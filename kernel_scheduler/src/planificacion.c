
#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
//t_list* l_execute; //no me importa el orden xq se ejeucta una vez a la vez
t_pcb* proc_exec;
t_list* l_block; // no me importa el orden xq la ejecucion con IO sucede en el momento
t_queue* q_susp_block;
t_queue* q_exit; //parece que no es necesario xq el proceso se destruye de una
char* algoritmos;


void planificador_largo_plazo(){ //saca un elemento de la cola de nuevos
    t_pcb* pcb;
    while(1){
        sem_wait(&sem_hay_proceso_new);
        pthread_mutex_lock(&mtx_new);
        pcb=(t_pcb*)queue_pop(cola_new);
        pthread_mutex_unlock(&mtx_new);
        pasar_a_ready(pcb);
    }
}

void planificador_corto_plazo()
{
    t_pcb* pcb;
    while(1) {
        sem_wait(&sem_hay_proceso_ready);
        pthread_mutex_lock(&mtx_ready);
        pcb = (t_pcb*)queue_pop(cola_ready);
        pthread_mutex_unlock(&mtx_ready);

        ejecutar_algoritmo()
    }
}

void ejecutar_algoritmo (t_pcb* pcb){
    if (strcmp(algoritmo,"FIFO") == 0) // Usamos el algoritmo que ya esta ingresado desde el obtener_config
        ejecutar_FIFO(pcb);
    else if (strcmp(algoritmo,"RR") == 0)
        ejecutar_RR(pcb);    
}

void ejecutar_FIFO(t_pcb* pcb)
{
    t_cpu* cpu = list_find(cpus_conectadas, esta_disponible_cpu);
    if (cpu == NULL) {
        log_info(logger, "No hay CPUs disponibles");
        queue_push(cola_ready, pcb);
        return;
    }
    pasar_a_exec(pcb, cpu);
}


void ejecutar_RR(t_pcb* pcb)
{
    //mutex? no xq se ejeucta una vez  por procesos, no esta desarrollado p/q procesos se avalanchen a usar este recurso
    //falta: nose si es necesario poner un semaforo de cpu_disponible asi cuando no hay cpu conectada no avanza aqui - aunque tiene mas sentido semaforo de cpu_disponible no conectados (puede estar conectado y estas ocupado)
    t_cpu* cpu = list_find(cpus_conectadas, esta_disponible_cpu);
    if (cpu == NULL) {
        log_info(logger, "No hay CPUs disponibles");
        queue_push(cola_ready, pcb);
        return;
    } // separar esto de RR, para que sea una funcion aparte, esto tambien sirve para FIFO
    pasar_a_exec(pcb, cpu);

    // timer solo acá, nunca toca FIFO
    t_cpu_aux* cpu_trabajando = malloc(sizeof(t_cpu_aux));
    pthread_mutex_lock(&mtx_exec);
    cpu_trabajando->cpu = cpu;
    cpu_trabajando->pcb_exec = pcb;
    pthread_t h_quantum;
    pthread_mutex_unlock(&mtx_exec);
    pthread_create(&h_quantum, NULL, contador_tiempo, (void*)cpu_trabajando);
    pthread_detach(h_quantum);
}


void ejecutar_algoritmo (t_pcb* pcb){
    if (strcmp(algoritmo,"FIFO") == 0) // Usamos el algoritmo que ya esta ingresado desde el obtener_config
        ejecutar_FIFO(pcb);
    else if (strcmp(algoritmo,"RR") == 0)
        ejecutar_RR(pcb);    
}



void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible){

        estados_t estado_anterior = proceso->estado;

        proceso->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;
        log_info(logger,"##(%d) Pasa del estado %s al estado EXECUTE",proceso->pid,estado_anterior);

        enviar_pid(cpu_disponible,proceso);
}

void pasar_a_ready(t_pcb* pcb){
    estados_t estado_anterior = pcb->estado;
    pcb->estado = READY;

    pthread_mutex_lock(&mtx_ready);
    queue_push(cola_ready,pcb);
    pthread_mutex_unlock(&mtx_ready);

    sem_post(&sem_hay_proceso_ready);

    log_info(logger, "## (%d) Pasa del estado %s al estado READY",
    pcb->pid, estado_anterior);

}



void pasar_a_exit(t_pcb* proceso){
    
    proceso->estado = EXIT;
    log_info(logger, "## (%d) Pasa al estado de EXIT",proceso->pid);

    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete,&proceso->pid,sizeof(int));
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    pthread_mutex_lock(&mtx_lista_procesos);
    list_remove_and_destroy_element(lista_procesos,list_index_of(lista_procesos, proceso),free);
    pthread_mutex_unlock(&mtx_lista_procesos);

    ejecutar_proceso();
}


void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso){
    t_paquete* paquete = crear_paquete(EJECUTAR_PROCESO);
    agregar_a_paquete(paquete,&proceso->pid,sizeof(int));
    enviar_paquete(paquete,cpu_disponible->socket_fd);
    eliminar_paquete(paquete);
}


void* contador_tiempo(void* arg){
    t_cpu_aux cpu_trabajando = (t_cpu_aux)arg
    int tiempo_quantum = config_get_int_value(config, "RR_QUANTUM");
    usleep(tiempo_quantum*1000); //pregunta: microsegundos
    //interrupcion es solo para tiempo de ejeucion en CPU no IO
    enviar_interrupcion(cpu_trabajando);
    return NULL; //pd; como es un puntero que apunta a cualquier cosa debe retornar algo
    //falta: que se cancele interrupcion cuando llega un opcode=solic_cpu
}


void pasar_a_block(t_pcb* proceso){
    estados_t estado_anterior = proceso->estado;
    proceso->estado=BLOCK;
        
    pthread_mutex_lock(&mtx_block);
    list_add(l_block,proceso);
    pthread_mutex_unlock(&mtx_block);

    sem_post(&sem_hay_proceso_block) //metimos proceso en bloqueo
    log_info(logger,"##(%d) Pasa del estado %s al estado %s",proceso->pid,estado_anterior,proceso->estado);
    
}
