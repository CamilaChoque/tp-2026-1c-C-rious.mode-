
#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
//t_list* l_execute; //no me importa el orden xq se ejeucta una vez a la vez
t_pcb* proc_exec;
t_list* l_block; // no me importa el orden xq la ejecucion con IO sucede en el momento
t_queue* q_susp_block;
t_queue* q_exit; //parece que no es necesario xq el proceso se destruye de una
char* algoritmos;

void resolver_bloqueo(){
    t_pcb* pcb;
    op_code operacion;
    while(1){
        sem_wait(&sem_hay_proceso_block); //si es mayor a cero funciona
        pthread_mutex_lock(&mtx_block);
        pcb=(t_pcb*)queue_pop(cola_block);
        pthread_mutex_unlock(&mtx_block);
        operacion=pcb->trabajo_externo;
        enviar_IO(operacion, proceso); //hace trabajar a la IO y si llega a FIN_IO lo recibe en atender_CPU
    }
}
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
void planificador_corto_plazo(){
    
    while(1){
        sem_wait(&sem_hay_proceso_ready);
        pthread_mutex_lock(&mtx_exec); //me equivoque
        pcb=(t_pcb*)queue_pop(cola_ready);
        pthread_mutex_unlock(&mtx_exec);
        pasar_a_exec(pcb);//xq el POP devuelve un void*
        //falta: extraer del config valor ALGORITMO y analizar si es FIFO,RR o MLQ
        /*
        si es FIFO: pasar a exec
        si es RR: pasar a exec + timer
        si es MLQ: crear n colas (cola structs?) segun propiedades del proceso ubicarlo a la cola prioritaria correspondientes y tomar de la 1era cola el proceso a CPU
        */
    }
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

void pasar_a_exec(t_pcb* pcb){
    pthread_t h_quantum;
    //mutex? no xq se ejeucta una vez  por procesos, no esta desarrollado p/q procesos se avalanchen a usar este recurso
    //falta: nose si es necesario poner un semaforo de cpu_disponible asi cuando no hay cpu conectada no avanza aqui - aunque tiene mas sentido semaforo de cpu_disponible no conectados (puede estar conectado y estas ocupado)
    t_cpu* cpu_disponible=list_find(cpus_conectadas,esta_disponible);
    if(cpu_disponible!=NULL){ //no hace falta evaluar si pcb es NULL x los semaforos de ready
        estados_t estado_anterior = pcb->estado;
        pthread_mutex_lock(&mtx_exec);
        proc_exec->pid=pcb->pid;
        proc_exec->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;
        pthread_mutex_unlock(&mtx_exec);

        log_info(logger,"##(%d) Pasa del estado %s al estado %s",proc_exec->pid,estado_anterior,proc_exec->estado);
        
        if(strcmp(algoritmo,"RR")==0){ //no va : va en uan funcion aparte
            t_cpu_aux cpu_trabajando;
            cpu_trabajando.cpu = cpu_disponible;
            cpu_trabajando.pcb_exec = proc_exec;
            pthread_create(&h_quantum,NULL,contador_tiempo,(void*)cpu_trabajando);
            pthread_detach(h_quantum);
        }

        enviar_pid(cpu_disponible,proc_exec);
        return cpu_disponible;
    }else{
        log_info(logger,"no hay cpu's disponibles ó no hay procesos para ejecutar"); //a evaluacion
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

void* contador_tiempo(void* arg){ //se creo t_cpu_aux xq el hilo solo puede recibir un parametro
    t_cpu_aux cpu_trabajando = (t_cpu_aux)arg
    int tiempo_quantum = config_get_int_value(config, "RR_QUANTUM");
    usleep(tiempo_quantum*1000); //pregunta: microsegundos
    //interrupcion es solo para tiempo de ejeucion en CPU no IO
    enviar_interrupcion(cpu_trabajando);
    return NULL; //pd; como es un puntero que apunta a cualquier cosa debe retornar algo
    //falta: que se cancele interrupcion cuando llega un opcode=solic_cpu
}


void enviar_interrupcion(t_cpu_aux cpu_trabajando){
    t_paquete* paquete = crear_paquete(DESALOJAR_FIN_QUANTUM); //se lo manda para que deje de trabajar la CPU 
    agregar_a_paquete(paquete,&cpu_trabajando.proceso_exec.pid,sizeof(int));
    enviar_paquete(paquete,cpu_trabajando.cpu.socket_fd);
    eliminar_paquete(paquete);
}

void pasar_a_block(t_pcb* proceso){

    pthread_mutex_lock(&mtx_exec);
    t_pcb* proc_sacado=queue_pop(q_execute);
    pthread_mutex_unlock(&mtx_exec);
    estados_t estado_anterior = proceso->estado;
    if(proc_sacado!=NULL && son_iguales(proc_sacado,proceso)){ //deberian coincidir pero se hace una evaluacion para contemplar el caso que NO
        proceso->estado=BLOCK;
        
        pthread_mutex_lock(&mtx_block);
        queue_push(q_block,proceso);
        pthread_mutex_unlock(&mtx_block);

        sem_post(&sem_hay_proceso_block) //metimos proceso en bloqueo
        log_info(logger,"##(%d) Pasa del estado %s al estado %s",proceso->pid,estado_anterior,proceso->estado);
        //falta: eliminar a proc_sacado xq no estoy haciendo nada con eso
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