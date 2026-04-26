
#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
t_queue* q_execute;
t_queue* q_block;
t_queue* q_susp_block;
t_queue* q_ready;
t_queue* q_exit;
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

        char* algoritmo = config_get_string_value(config, "ALGORITHM");
        if (strcmp(algoritmo, "FIFO") == 0)
            ejecutar_FIFO(pcb);
        else if (strcmp(algoritmo, "RR") == 0)
            ejecutar_RR(pcb);
    }
}

void planificador_corto_plazo(){
    
    while(1){
        sem_wait(&sem_hay_proceso_ready);
        pthread_mutex_lock(&mtx_exec);
        pcb=(t_pcb*)queue_pop(cola_ready);
        pthread_mutex_unlock(&mtx_exec);
        pasar_a_exec(pcb);//xq el POP devuelve un void*
    }
}


void pasar_a_ready(t_pcb* pcb){
    char* nombres_estados[] = {"NEW","READY","EXEC","BLOCK","EXIT"};
    estados_t estado_anterior = pcb->estado;

    pcb->estado = READY;

    pthread_mutex_lock(&mtx_ready);
    queue_push(cola_ready,pcb);
    pthread_mutex_unlock(&mtx_ready);

    sem_post(&sem_hay_proceso_ready);

    log_info(logger, "## (%d) Pasa del estado %s al estado READY",
    pcb->pid, nombres_estados[estado_anterior]);
    // Aca el signo de pregunta es un condicional en el log, si el estado anterior era new, entonces imprime NEW, si no BLOCK.

}



void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible){

        estados_t estado_anterior = proceso->estado;

        proceso->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;
        log_info(logger,"##(%d) Pasa del estado %s al estado EXECUTE",proceso->pid,estado_anterior);

        enviar_pid(cpu_disponible,proceso);
}



bool esta_disponible_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    return cpu->estado==LIBRE;
}
bool esta_disponible_io(void* arg){
    t_io* io = (t_io*)arg;
    return io->estado==LIBRE;
}

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso){
    t_paquete* paquete = crear_paquete(EJECUTAR_PROCESO);
    agregar_a_paquete(paquete,&proceso->pid,sizeof(int));
    enviar_paquete(paquete,cpu_disponible->socket_fd);
    eliminar_paquete(paquete);
}


t_pcb* ejecutar_proceso(){
    //falta semaforo contador

    pthread_mutex_lock(&mtx_ready);
    t_pcb* proc_elegido = queue_pop(q_ready);
    pthread_mutex_unlock(&mtx_ready);
    pasar_a_exec(elegido);
    t_cpu_aux cpu_trabajando;
    cpu_trabajando.cpu = cpu_elegido;
    cpu_trabajando.proceso_exec = proc_elegido;
    if(strcmp(algoritmo,"RR")==0){
        pthread_create(&hilo_quantum,NULL,contador_tiempo,(void*)cpu_trabajando);
    }

}

void* contador_tiempo(void* arg){
    t_cpu_aux cpu_trabajando = (t_cpu_aux)arg
    int tiempo_quantum = config_get_int_value(config, "RR_QUANTUM");
    usleep(tiempo_quantum*1000); //microsegundos
    enviar_interrupcion(cpu_trabajando);
    return NULL; //pd; como es un puntero que apunta a cualquier cosa debe retornar algo
}


void enviar_interrupcion(t_cpu_aux cpu_trabajando){
    t_paquete* paquete = crear_paquete(DESALOJAR_FIN_QUANTUM);
    agregar_a_paquete(paquete,&cpu_trabajando.proceso_exec.pid,sizeof(int));
    enviar_paquete(paquete,cpu_trabajando.cpu.socket_fd);
    eliminar_paquete(paquete);
}

void pasar_a_block(op_code operacion){
    pthread_mutex_lock(&mtx_block);
    t_pcb* proc_elegido=queue_pop(q_execute);
    pthread_mutex_unlock(&mtx_block);

    estados_t estado_anterior = proc_elegido->estado;
    proc_elegido->estado=BLOCK;
    
    pthread_mutex_lock(&mtx_block);
    queue_push(q_block,proc_elegido);
    pthread_mutex_lock(&mtx_block);

    log_info(logger,"##(%d) Pasa del estado %s al estado %s",proc_elegido->pid,estado_anterior,proc_elegido->estado);
    switch (operacion){
        case SYSCALL_IO_SLEEP: enviar_IO(IO_SLEEP,proc_elegido); break;
        case SYSCALL_IO_STDIN: enviar_IO(IO_STDIN,proc_elegido); break;
        case SYSCALL_IO_STDOUT: enviar_IO(IO_STDOUT,proc_elegido); break;
    default: log_error(logger,"Error de operacion para bloquear proceso") break;
    }
}

enviar_IO(op_code operacion, t_pcb proceso){

    t_io* io_disponible=list_find(ios_conectadas,esta_disponible);
    if(io_disponible!=NULL){
        t_paquete* paquete = crear_paquete(operacion);
        agregar_a_paquete(paquete,&proceso.pid,sizeof(int));
        enviar_paquete(paquete,io_disponible->socket_fd);
        eliminar_paquete(paquete);
    }else{
        log_info(logger,"no hay io's disponibles para enviar mensaje"); //a evaluacion
        return NULL;
    }
}



// Falta ejecutar_FIFO
// Probar con este

// ejecutar_FIFO: solo busca CPU y ejecuta
void ejecutar_FIFO(t_pcb* pcb)
{
    t_cpu* cpu = list_find(cpus_conectadas, esta_disponible_cpu);
    if (cpu == NULL) {
        log_info(logger, "No hay CPUs disponibles");
        queue_push(cola_ready, pcb);
        return;
    }
    pasar_a_exec(pcb, cpu);
    // sin timer
}

//Probar este RR

// ejecutar_RR: busca CPU, ejecuta, Y arranca el timer
// void ejecutar_RR(t_pcb* pcb)
// {
//     t_cpu* cpu = list_find(cpus_conectadas, esta_disponible_cpu);
//     if (cpu == NULL) {
//         log_info(logger, "No hay CPUs disponibles");
//         queue_push(cola_ready, pcb);
//         return;
//     }
//     pasar_a_exec(pcb, cpu);

//     // timer solo acá, nunca toca FIFO
//     t_cpu_aux* cpu_trabajando = malloc(sizeof(t_cpu_aux));
//     cpu_trabajando->cpu = cpu;
//     cpu_trabajando->pcb_exec = pcb;
//     pthread_t h_quantum;
//     pthread_create(&h_quantum, NULL, contador_tiempo, (void*)cpu_trabajando);
//     pthread_detach(h_quantum);
// }