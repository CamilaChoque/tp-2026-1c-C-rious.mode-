
#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
t_queue* q_execute;
t_queue* q_block;
t_queue* q_susp_block;
t_queue* q_ready;
t_queue* q_exit;
char* algoritmos;



void pasar_a_ready(t_pcb* proceso){
    proceso->estado=READY;
    queue_push(q_ready,proceso);
}

t_cpu* pasar_a_exec(t_pcb* proceso){
    //pcb_t* elegido = queue_pop(q_ready);
    t_cpu* cpu_disponible=list_find(cpus_conectadas,esta_disponible);
    if(cpu_disponible!=NULL){
        proceso->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;
        
        enviar_pid(cpu_disponible,proceso);
        return cpu_disponible;
    }else{
        log_info(logger,"no hay cpu's disponibles"); //a evaluacion
        return NULL;
    }
}

bool esta_disponible(t_cpu cpu){
    return cpu.estado==LIBRE;
}

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso){
    t_paquete* paquete = crear_paquete(EJECUTAR_PROCESO);
    agregar_a_paquete(paquete,&proceso->pid,sizeof(int));
    enviar_paquete(paquete,cpu_disponible->socket_fd);
    eliminar_paquete(paquete);
}

/*t_pcb* ejecutar_algoritmo(){ //cuando sea multinivel
    char* algoritmos_string;
    algoritmos_string = config_get_string_value(config, "QUEUES_ALGORITHMS");
    algoritmos = string_get_string_as_array(algoritmos_string);
    //la idea es elegir RR o FIFO

}*/


t_pcb* ejecutar_RR(){
    t_pcb* proc_elegido = queue_pop(q_ready);
    t_cpu* cpu_elegido = pasar_a_exec(elegido);
    t_cpu_aux cpu_trabajando;
    cpu_trabajando.cpu = cpu_elegido;
    cpu_trabajando.proceso_exec = proc_elegido;
    pthread_create(&hilo_quantum,NULL,contador_tiempo,(void*)cpu_trabajando);
    //creo otro hilo xq al ser un algoritmo que puede o no elegirse entonces no voy a tocar el atender_cpu + esta bueno abstraerse y separar logicas y tareas propia de un algoritmo
    pthread_create(&rta_cpu)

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
