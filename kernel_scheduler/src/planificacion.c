#include "../include/planificacion.h"

void ejecutar_algoritmo(t_pcb* pcb);
void ejecutar_FIFO(t_pcb* pcb);
void ejecutar_RR(t_pcb* pcb);
char* estado_a_string(estados_t estado);
t_cpu* despachar_proceso(t_pcb* pcb);

t_queue* cola_new;
t_queue* cola_ready;
//t_pcb* proc_exec; Se lo saca xq la CPU ya lleva incorporado el proceso que ejecutara
t_list* l_block; // no me importa el orden xq la ejecucion con IO sucede en el momento
t_list* l_exec;
char* algoritmos;


void planificador_largo_plazo(){ 
    t_pcb* pcb;
    while(1){
        sem_wait(&sem_hay_proceso_new);
        pthread_mutex_lock(&mtx_new);
        pcb=(t_pcb*)queue_pop(cola_new);
        pthread_mutex_unlock(&mtx_new);
        bool confirmacion = enviar_proceso_a_km(pcb, pcb->path_instrucciones);
        if(confirmacion){
            pasar_a_ready(pcb);
            
        }else{
            pasar_a_exit(pcb,NULL, "OUT_OF_MEMORY");
        }
        
    }
}

void planificador_corto_plazo()
{
    t_pcb* pcb;
    while(1) {
        sem_wait(&sem_hay_proceso_ready);
        sem_wait(&sem_hay_cpu_libre);

        pthread_mutex_lock(&mtx_ready);
        pcb = (t_pcb*)queue_pop(cola_ready);
        pthread_mutex_unlock(&mtx_ready);

        ejecutar_algoritmo(pcb);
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
    t_cpu* cpu = despachar_proceso(pcb);
    if (cpu == NULL)
    log_info(logger, "## (%d) No hay CPU disponible, vuelve a READY", pcb->pid);
}



void ejecutar_RR(t_pcb* pcb)
{
    t_cpu* cpu = despachar_proceso(pcb);
    if (cpu == NULL)
    {
        log_info(logger, "## (%d) No hay CPU disponible, vuelve a READY", pcb->pid);
        return;
    }

    t_cpu_aux* cpu_trabajando = malloc(sizeof(t_cpu_aux));
    cpu_trabajando->cpu = cpu;
    cpu_trabajando->proceso_exec = pcb;

    // h_quantum era una variable local que se usaba en RR, lo pase como info parte del struct t_cpu_aux asi lo puedo usar en el atender_io para encontrar la referencia.
    pthread_create(&(cpu->h_quantum), NULL, contador_tiempo, (void*)cpu_trabajando);
    pthread_detach(cpu->h_quantum);
}

// se intenta imprimir un enum(estados_t) directamente con %s, esto imprime char, no numeros, me va a dar segment fault creo
// falta una funcion aux char* estado_a_string(estados_t estado) por ejemplo, para que me devuelva los estados en texto., sucede lo mismo en pasar_a_ready
void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible){

        estados_t estado_anterior = proceso->estado;

        proceso->estado=EXECUTE;
        cpu_disponible->estado=OCUPADO;

        cpu_disponible->proceso_actual = proceso;
        log_info(logger,"## (%d) Pasa del estado %s al estado EXECUTE",proceso->pid, estado_a_string(estado_anterior));

        enviar_pid(cpu_disponible,proceso);
}

void pasar_a_ready(t_pcb* pcb){
    estados_t estado_anterior = pcb->estado;
    pcb->estado = READY;

    pthread_mutex_lock(&mtx_ready);
    queue_push(cola_ready,pcb);
    pthread_mutex_unlock(&mtx_ready);

    sem_post(&sem_hay_proceso_ready); //y

    log_info(logger, "## (%d) Pasa del estado %s al estado READY", pcb->pid, estado_a_string(estado_anterior));
}

void pasar_a_block(t_pcb* proceso, t_cpu* cpu){
    estados_t estado_anterior = proceso->estado;
    proceso->estado=BLOCK;
        
    pthread_mutex_lock(&mtx_block);
    list_add(l_block,proceso);
    pthread_mutex_unlock(&mtx_block);

    pthread_mutex_lock(&mtx_cpus);
    cpu->estado = LIBRE;
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&mtx_cpus);

    sem_post(&sem_hay_proceso_block);
    sem_post(&sem_hay_cpu_libre);
    log_info(logger,"## (%d) Pasa del estado %s al estado %s", proceso->pid, estado_a_string(estado_anterior), estado_a_string(proceso->estado));
    
}

void pasar_a_exit(t_pcb* proceso, t_cpu* cpu, char* motivo){
    proceso->estado = EXIT;

    log_info(logger, "## (%d) Pasa al estado de EXIT",proceso->pid);
    log_info(logger,"## (%d) Finalizo su ejecucion con motivo de %s",proceso->pid,motivo);

    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete,&proceso->pid,sizeof(int));
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);


    pthread_mutex_lock(&mtx_cpus);
    cpu->estado = LIBRE;
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&mtx_cpus);

    sem_post(&sem_hay_cpu_libre);

    free(proceso);

}


void* contador_tiempo(void* arg){
    t_cpu_aux* cpu_trabajando = (t_cpu_aux*)arg;
    int tiempo_quantum = config_get_int_value(config, "RR_QUANTUM");
    usleep(tiempo_quantum*1000); //pregunta: microsegundos
    //interrupcion es solo para tiempo de ejeucion en CPU no IO
    enviar_interrupcion(*cpu_trabajando);
    free(cpu_trabajando);

    return NULL; //pd; como es un puntero que apunta a cualquier cosa debe retornar algo
    //falta: que se cancele interrupcion cuando llega un opcode=solic_cpu
}



void cancelar_quantum_y_liberar_cpu(int socket)
{
    pthread_mutex_lock(&mtx_cpus);
    socket_a_buscar = socket;
    t_cpu* cpu = list_find(cpus_conectadas, socket_cpu_encontrado);
    if (cpu != NULL)
    {
        if (strcmp(algoritmo, "RR") == 0)
        {
            pthread_cancel(cpu->h_quantum);
            log_info(logger, "## Quantum cancelado para PID %d", cpu->proceso_actual->pid);
        }
        cpu->estado = LIBRE;
    }
    pthread_mutex_unlock(&mtx_cpus);
    sem_post(&sem_hay_cpu_libre);
}