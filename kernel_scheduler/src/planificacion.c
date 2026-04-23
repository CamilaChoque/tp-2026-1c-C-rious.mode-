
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

void pasar_a_exec(t_pcb* proceso){
    //pcb_t* elegido = queue_pop(q_ready);
    t_cpu* cpu_disponible=list_find(cpus_conectadas,esta_disponible);
    if(cpu_disponible!=NULL){
        proceso->estado=EXECUTE;
        enviar_pid(cpu_disponible,proceso);
    }else{
        log_info(logger,"no hay cpu's disponibles"); //a evaluacion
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

t_pcb* ejecutar_algoritmo(){
    char* algoritmos_string;
    algoritmos_string = config_get_string_value(config, "QUEUES_ALGORITHMS");
    algoritmos = string_get_string_as_array(algoritmos_string);

}

