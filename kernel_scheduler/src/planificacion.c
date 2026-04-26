
#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
t_queue* q_execute;
t_queue* q_block;
t_queue* q_susp_block;
t_queue* q_ready;
t_queue* q_exit;
char* algoritmos;





void pasar_a_ready(t_pcb* pcb){

    estados_t estado_anterior = pcb->estado;

    if (estado_anterior == NEW){
        pthread_mutex_lock(&mtx_new);
        queue_pop(cola_new);
        pthread_mutex_unlock(&mtx_new);
    } else if (estado_anterior == BLOCK){
        pthread_mutex_lock(&mtx_block);
        queue_pop(cola_block);
        pthread_mutex_unlock(&mtx_block);
    }

    pcb->estado = READY;

    pthread_mutex_lock(&mtx_ready);
    queue_push(cola_ready,pcb);
    pthread_mutex_unlock(&mtx_ready);

    sem_post(&sem_hay_proceso_ready);

    log_info(logger, "## (%d) Pasa del estado %s al estado READY",
    pcb->pid, estado_anterior == NEW ? "NEW" : "BLOCK");
    // Aca el signo de pregunta es un condicional en el log, si el estado anterior era new, entonces imprime NEW, si no BLOCK.

}

void pasar_a_exec(){
    pcb_t* elegido = queue_pop(q_ready);
    t_cpu* cpu_disponible=list_find(cpus_conectadas,esta_disponible);
    if(cpu_disponible!=NULL){
        estados_t estado_anterior = elegido->estado;
        elegido->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;
        log_info(logger,"##(%d) Pasa del estado %s al estado %s",elegido->pid,estado_anterior,elegido->estado);
        
        if(strcmp(algoritmo,"RR")==0){
            pthread_create(&hilo_quantum,NULL,contador_tiempo,(void*)cpu_trabajando);
        }

        enviar_pid(cpu_disponible,proceso);
        return cpu_disponible;
    }else{
        log_info(logger,"no hay cpu's disponibles"); //a evaluacion
        return NULL;
    }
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


t_pcb* ejecutar_proceso(){ //nooo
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

void* contador_tiempo(void* arg){ //se creo t_cpu_aux xq el hilo solo puede recibir un parametro
    t_cpu_aux cpu_trabajando = (t_cpu_aux)arg
    int tiempo_quantum = config_get_int_value(config, "RR_QUANTUM");
    usleep(tiempo_quantum*1000); //pregunta: microsegundos
    if(cpu_trabajando.cpu.estado==) //si cpu esta coupado sigue con el proceso sino esta ocupado es xq esta trabajando la IO
    enviar_interrupcion(cpu_trabajando);
    return NULL; //pd; como es un puntero que apunta a cualquier cosa debe retornar algo
}


void enviar_interrupcion(t_cpu_aux cpu_trabajando){
    t_paquete* paquete = crear_paquete(DESALOJAR_FIN_QUANTUM); //se lo manda para que deje de trabajar la CPU 
    agregar_a_paquete(paquete,&cpu_trabajando.proceso_exec.pid,sizeof(int));
    enviar_paquete(paquete,cpu_trabajando.cpu.socket_fd);
    eliminar_paquete(paquete);
}

void pasar_a_block(t_pcb* proceso){
    pthread_mutex_lock(&mtx_block);
    t_pcb* proc_sacado=queue_pop(q_execute);
    pthread_mutex_unlock(&mtx_block);
    estados_t estado_anterior = proceso->estado;
    if(proc_sacado!=NULL && son_iguales(proc_sacado,proceso)){ //deberian coincidir pero se hace una evaluacion para contemplar el caso que NO
        proceso->estado=BLOCK;
        
        pthread_mutex_lock(&mtx_block);
        queue_push(q_block,proceso);
        pthread_mutex_unlock(&mtx_block);

        log_info(logger,"##(%d) Pasa del estado %s al estado %s",proceso->pid,estado_anterior,proceso->estado);
    }else{
        log_info(logger,"%s->BLOCK : No hay coincidencia entre procesos",estado_anterior);
    }
}

bool son_iguales(t_pcb proceso_aux , t_pcb proceso_original){
    return proceso_aux.pid==proceso_original.pid;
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

void pasar_a_exit(t_pcb* proceso){

}