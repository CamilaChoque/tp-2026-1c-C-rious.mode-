#include "../include/planificacion.h"
#include "../include/serializacion.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"


void ejecutar_algoritmo(t_pcb* pcb);
void ejecutar_FIFO(t_pcb* pcb);
void ejecutar_RR(t_pcb* pcb);
char* estado_a_string(estados_t estado);
t_cpu* despachar_proceso(t_pcb* pcb);
t_cpu* cpu_candidata_desalojo = NULL;
uint8_t peor_prioridad_vista = -1;

void planificador_largo_plazo(){ 
    t_pcb* pcb;
    while(1){
        sem_wait(&sem_permitir_planificacion_LP);
        sem_post(&sem_permitir_planificacion_LP);

        sem_wait(&sem_hay_proceso_new);
        pthread_mutex_lock(&mtx_new);
        pcb=(t_pcb*)queue_pop(cola_new);
        pthread_mutex_unlock(&mtx_new);

        //op_code operacion = enviar_proceso_a_km(pcb, pcb->path_instrucciones);
        enviar_proceso_a_km(pcb, pcb->path_instrucciones);
        sem_wait(&sem_proceso_creado);
        pasar_a_ready(pcb);
    }
}

void planificador_corto_plazo()
{
    t_pcb* pcb;
    while(1) {

        sem_wait(&sem_hay_proceso_ready);
        sem_wait(&sem_hay_cpus_libre);

        //iniciamos la planificación ya que los primeros dos semaforos se cumplen
        sem_wait(&sem_permitir_planificacion_CP);
        sem_post(&sem_permitir_planificacion_CP);
        pcb = buscar_siguiente_proceso_CMN();
        if(pcb != NULL){ //si hay cpus libres vamos por aqui
                ejecutar_algoritmo(pcb);        
                /* 
                Si llega uno nuevo, le aplicamos su algoritmo correspondiente segun su cola/prioridad
                Si llega por mutex, se vuelve a asignar un algoritmo, puede que sea distinto por la herencia de prioridades
                Si llega por IO, creamos de nuevo el timer del quantum
                */
        } else{
            // Estos sem_post estan colocados porque descontamos antes con el sem_wait y debemos restaurar su valor por si pcb==null
            sem_post(&sem_hay_cpus_libre); 
            sem_post(&sem_hay_proceso_ready); 
        }      
    }
}

/*void planificador_mediano_plazo(){
    
}*/
void ejecutar_algoritmo (t_pcb* pcb)
{
    char* algoritmo_a_aplicar = planification_algorithm;

    if(strcmp(planification_algorithm,"CMN") == 0)
    {
        algoritmo_a_aplicar = queue_algorithms[pcb->prioridad_actual];
    }

    if (strcmp(algoritmo_a_aplicar,"FIFO") == 0)
    {
        ejecutar_FIFO(pcb);
    }
    else if (strcmp(algoritmo_a_aplicar,"RR") == 0)
    { 
        ejecutar_RR(pcb);    
    }
}

void ejecutar_FIFO(t_pcb* pcb)
{
    t_cpu* cpu = despachar_proceso(pcb);
    if(cpu == NULL)
    {
        return;
    }
    // cpu->proceso_actual = pcb;
}

void ejecutar_RR(t_pcb* pcb)
{
    t_cpu* cpu=despachar_proceso(pcb);

    if(cpu == NULL) return;

    /*pthread_mutex_lock(&mtx_cpus);
    cpu->proceso_actual=pcb;
    pthread_mutex_unlock(&mtx_cpus);*/
    pthread_t h_nuevo;
    //pthread_create(&(h_nuevo), NULL, contador_quantum, (void*)cpu);
    if (pthread_create(&h_nuevo, NULL, contador_quantum, (void*)cpu) == 0) {
        pthread_detach(h_nuevo);
        pthread_mutex_lock(&cpu->mtx_cpu);
        cpu->h_quantum=h_nuevo;
        pthread_mutex_unlock(&cpu->mtx_cpu);
    }

    
}

// se intenta imprimir un enum(estados_t) directamente con %s, esto imprime char, no numeros, me va a dar segment fault creo
// falta una funcion aux char* estado_a_string(estados_t estado) por ejemplo, para que me devuelva los estados en texto., sucede lo mismo en pasar_a_ready
//
void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible){
    //el semaforo de cpu libres se desconto antes por el planif de corto plazo -> aca no descontamos la cant de cpus libres
        if(proceso!=NULL){

            pthread_mutex_lock(&cpu_disponible->mtx_cpu);
            cpu_disponible->estado=OCUPADO;
            cpu_disponible->proceso_actual = proceso;
            pthread_mutex_unlock(&cpu_disponible->mtx_cpu);
            
            pthread_mutex_lock(&mtx_exec);
            list_add(l_exec,proceso);
            pthread_mutex_unlock(&mtx_exec);

            uint32_t pid_guardado;

            estados_t estado_anterior = cambiar_estado(proceso,EXECUTE);
            pthread_mutex_lock(&proceso->mtx_pcb);
            pid_guardado = proceso->pid;
            log_info(logger,"## (%d) Pasa del estado %s al estado %s",
                    pid_guardado,
                    estado_a_string(estado_anterior),
                    estado_a_string(EXECUTE));

            pthread_mutex_unlock(&proceso->mtx_pcb);
            enviar_pid(cpu_disponible,pid_guardado);

        }else{
            log_warning(logger,"El proceso a finalizar no existe");
        }
        
}

void pasar_a_ready(t_pcb* pcb){

    estados_t estado_anterior = cambiar_estado(pcb,READY);
    pthread_mutex_lock(&pcb->mtx_pcb);
    uint32_t pid_guardado = pcb->pid;
    int prioridad_guardada = pcb->prioridad_actual;
    pthread_mutex_unlock(&pcb->mtx_pcb);
    
    int indice_cola = 0;
    
    if(strcmp(planification_algorithm,"CMN") == 0) //Este seria el condicional que valida que la prioridad siempre este en el mismo rango de la cantidad de colas N-1
    {
        if (prioridad_guardada < 0 || prioridad_guardada >= cantidad_de_colas)
        {
            log_error(logger, "PID %u con prioridad invalida (%d). abortando.",pid_guardado, prioridad_guardada);
            pasar_a_exit(pcb, "INVALID_PRIORITY");
            return;
        }
        indice_cola = prioridad_guardada;
    }
    
    pthread_mutex_lock(&mtx_colas_ready[indice_cola]);
    queue_push(colas_ready[indice_cola],pcb);
    log_debug(logger,"proceso %d fue insertado a la cola %d",pid_guardado,indice_cola);
    log_info(logger, "## (%d) Pasa del estado %s al estado %s", pid_guardado,
            estado_a_string(estado_anterior),
            estado_a_string(READY));
    pthread_mutex_unlock(&mtx_colas_ready[indice_cola]);
    

    if(strcmp(planification_algorithm,"CMN") == 0)
    {
        evaluar_desalojo_por_prioridad(pcb);
    }

    sem_post(&sem_hay_proceso_ready);

}

void pasar_a_susp_ready(t_pcb* pcb){

    estados_t estado_anterior = cambiar_estado(pcb, SUSP_READY);
    pthread_mutex_lock(&pcb->mtx_pcb);
    uint32_t pid_guardado = pcb->pid;
    pthread_mutex_unlock(&pcb->mtx_pcb);

    

    pthread_mutex_lock(&mtx_susp_ready);
    list_add(l_susp_ready,pcb);
    pthread_mutex_unlock(&mtx_susp_ready);

    log_info(logger, "## (%d) Pasa del estado %s al estado %s",
            pid_guardado,
            estado_a_string(estado_anterior),
            estado_a_string(SUSP_READY));
}


void pasar_a_block(t_pcb* proceso){


    estados_t estado_anterior = cambiar_estado(proceso,BLOCK);
    pthread_mutex_lock(&(proceso->mtx_pcb));
    pthread_create(&(proceso->h_espera), NULL, contador_espera, (void*)proceso);
    pthread_detach(proceso->h_espera); //en el reporte no decia de un mtx aca, pero siendo que contador_espera es algo que se usara por otros procesos, y no lleva un mtx interno, preferi ponerle mtx, aunque una mejor implementacion seria dejarlo dentro, a tomar en cuenta
    uint32_t pid = proceso->pid;
    pthread_mutex_unlock(&(proceso->mtx_pcb));

     pthread_mutex_lock(&mtx_block);
    list_add(l_block,proceso);
    pthread_mutex_unlock(&mtx_block);

    sem_post(&sem_hay_proceso_block);
    log_info(logger,"## (%d) Pasa del estado %s al estado %s",
            pid,
            estado_a_string(estado_anterior),
            estado_a_string(BLOCK));
}

void pasar_a_susp_block(t_pcb* proceso){
    
    estados_t estado_anterior = cambiar_estado(proceso,SUSP_BLOCK);
    pthread_mutex_lock(&proceso->mtx_pcb);
    proceso->tiempo_ingreso_suspension = obtener_time_actual_ms();
    uint32_t pid = proceso->pid;
    pthread_mutex_unlock(&proceso->mtx_pcb);

    enviar_KM(SUSPENDER_PROCESO,&pid);
    
    log_info(logger,"## (%d) Pasa del estado %s al estado %s", pid, estado_a_string(estado_anterior), estado_a_string(SUSP_BLOCK));
}


void pasar_a_exit(t_pcb* proceso, char* motivo){
    
    estados_t estado_anterior = cambiar_estado(proceso,EXIT);
    pthread_mutex_lock(&proceso->mtx_pcb);
    log_info(logger, "## (%d) Pasa al estado de %s al estado %s",proceso->pid,estado_a_string(estado_anterior), estado_a_string(EXIT));
    log_info(logger,"## (%d) Finalizó su ejecucion con motivo de %s",proceso->pid,motivo);

    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer,(uint32_t)proceso->pid);

    enviar_a_memoria_protegido(paquete);
    eliminar_paquete(paquete);

    if(proceso->path_instrucciones != NULL)
    {
        free(proceso->path_instrucciones);
    }
    if(proceso->h_espera != 0)
    {
        pthread_cancel(proceso->h_espera);
        proceso->h_espera = 0;
    }

    if(proceso_consumidor->peticion_externa==IO_STDOUT){
        if(proceso_consumidor->contexto_io != NULL){
            t_pedido_io_stdout *pedido = (t_pedido_io_stdout *)proceso_consumidor->contexto_io;
            
            if(pedido->bytes != NULL){
                free(pedido->bytes); // 1. Liberás el string/buffer interno
            }
        }
    }

    if(proceso_consumidor->peticion_externa != 0){
        proceso_consumidor->peticion_externa=0;
    }
    
    if(proceso_consumidor->contexto_io != NULL){
        free(proceso_consumidor->contexto_io);
        proceso_consumidor->contexto_io = NULL;
    }
    pthread_mutex_unlock(&proceso->mtx_pcb);
    
    pthread_mutex_destroy(&(proceso->mtx_pcb));

    free(proceso);
}


void* contador_quantum(void* arg){
    t_cpu* cpu_trabajando = (t_cpu*)arg;
    pthread_t mi_id = pthread_self();


    pthread_mutex_lock(&cpu_trabajando->mtx_cpu);
    if(cpu_trabajando->proceso_actual == NULL) {
        pthread_mutex_unlock(&cpu_trabajando->mtx_cpu);
        return NULL;
    }
    uint32_t pid_al_iniciar = cpu_trabajando->proceso_actual->pid;
    pthread_mutex_unlock(&cpu_trabajando->mtx_cpu);

    /*pthread_mutex_lock(&mtx_cpus);
    uint32_t pid_al_iniciar = cpu_trabajando->proceso_actual->pid;
    pthread_mutex_unlock(&mtx_cpus);*/

    usleep(rr_quantum*1000); //usleep: entiende microsegundos
    
    pthread_mutex_lock(&cpu_trabajando->mtx_cpu);

    /*if(cpu_trabajando->proceso_actual != NULL && cpu_trabajando->h_quantum==mi_id) //corroboramos que el hilo siga vivo a estas instancias (si son diferentes es porque h_quantum es cero -> murio alguien la cancelo)
    {
        uint32_t pid_guardado = cpu_trabajando->proceso_actual->pid;

        if(pid_guardado == pid_al_iniciar)
        {
            enviar_interrupcion(cpu_trabajando,DESALOJAR_FIN_QUANTUM);
            cpu_trabajando->h_quantum=0;
        }
        //interrupcion es solo para tiempo de ejeucion en CPU no IO
    }*/
    if(cpu_trabajando->h_quantum == mi_id && cpu_trabajando->proceso_actual != NULL && cpu_trabajando->proceso_actual->pid == pid_al_iniciar) 
    {
        enviar_interrupcion(cpu_trabajando, DESALOJAR_FIN_QUANTUM);
        cpu_trabajando->h_quantum = 0;
    }
    pthread_mutex_unlock(&cpu_trabajando->mtx_cpu);
    //free(cpu_trabajando); si se libera la lista tendra un espacio liberado
    return NULL; //xq; como es un puntero que apunta a cualquier cosa debe retornar algo
}

void* contador_espera(void *arg){
    t_pcb* proceso = (t_pcb*)arg;
    pthread_t mi_id = pthread_self();
    
    
    pthread_mutex_lock(&proceso->mtx_pcb);
    uint32_t pid = proceso->pid;
    bool es_block = proceso->estado == BLOCK;
    pthread_mutex_unlock(&proceso->mtx_pcb);

    usleep(suspension_timeout*1000); //usleep: entiende microsegundos
    if (proceso->h_espera == mi_id && es_block) 
    {
        proceso->h_espera = 0; 
        log_debug(logger, "## (%d) - Timeout de suspensión vencido. Pasando a SUSP-BLOCK", pid);
        pasar_a_susp_block(proceso); 
    }else{
        log_debug(logger,"No pasa a susp-block felicitaciones");
    }

    return NULL; 
}



void cancelar_quantum(void* arg)
{
    t_cpu* cpu = (t_cpu*)arg;
    if (cpu == NULL) return;
    pthread_mutex_lock(&cpu->mtx_cpu);
    if (cpu->proceso_actual != NULL && cpu->h_quantum != 0){

        char* algoritmo_actual = planification_algorithm;
        uint32_t pid_aux;
        int prioridad_aux;

        pthread_mutex_lock(&cpu->proceso_actual->mtx_pcb);
        pid_aux = cpu->proceso_actual->pid;
        prioridad_aux = cpu->proceso_actual->prioridad_actual;
        pthread_mutex_unlock(&cpu->proceso_actual->mtx_pcb);

        if (strcmp(planification_algorithm, "CMN") == 0)
        {
            algoritmo_actual = queue_algorithms[prioridad_aux];
        }

        if(strcmp(algoritmo_actual,"RR")==0)
        {
            //pthread_cancel(cpu->h_quantum);
            log_debug(logger, "## Quantum cancelado para PID %u", pid_aux);
            cpu->h_quantum = 0; // Lo reseteamos - usar cancel corre riesgo de cancelar la operacion y atrape un mutex y la lleve con ella
        }
    }

    pthread_mutex_unlock(&cpu->mtx_cpu);
}

void cancelar_quantum_sin_mutex(void* arg)
{
    t_cpu* cpu = (t_cpu*)arg;
    if (cpu != NULL && cpu->proceso_actual != NULL && cpu->h_quantum != 0)
    {
        char* algoritmo_actual = planification_algorithm;
        uint32_t pid_aux;
        int prioridad_aux;
    
        pthread_mutex_lock(&cpu->proceso_actual->mtx_pcb);
        pid_aux = cpu->proceso_actual->pid;
        prioridad_aux = cpu->proceso_actual->prioridad_actual;
        pthread_mutex_unlock(&cpu->proceso_actual->mtx_pcb);

        if (strcmp(planification_algorithm, "CMN") == 0)
        {
            algoritmo_actual = queue_algorithms[prioridad_aux];
        }

        if(strcmp(algoritmo_actual,"RR")==0)
        {
            //pthread_cancel(cpu->h_quantum);
            log_debug(logger, "## Quantum cancelado para PID %u", pid_aux);
            cpu->h_quantum = 0; // Lo reseteamos - usar cancel corre riesgo de cancelar la operacion y atrape un mutex y la lleve con ella
        }
    }
}

void cancelar_h_espera(void *arg)
{
    t_pcb *proceso =(t_pcb*)arg;

    if (proceso == NULL) {
        return;
    }

    pthread_mutex_lock(&proceso->mtx_pcb);
    if (proceso->h_espera != 0)
    {
        uint32_t pid_aux = proceso->pid; 
        proceso->h_espera = 0;           
        
        log_debug(logger, "## H_espera cancelado para PID %u", pid_aux);
    }

    pthread_mutex_unlock(&proceso->mtx_pcb);
}



t_pcb* buscar_siguiente_proceso_CMN() // itera sobre el array de colas desde el mayor al de menor prioridad y extrae el pcb para retornarlo para su ejecucion
{
    t_pcb* pcb_encontrado = NULL;
    int i = 0;

    while(i < cantidad_de_colas && pcb_encontrado == NULL)
    {
        pthread_mutex_lock(&mtx_colas_desalojados[i]);
        if(!queue_is_empty(colas_desalojados_compactacion[i]))
        {
            pcb_encontrado = (t_pcb*)queue_pop(colas_desalojados_compactacion[i]);
            pthread_mutex_unlock(&mtx_colas_desalojados[i]);
            break;
        }
        else{
            pthread_mutex_unlock(&mtx_colas_desalojados[i]);
        }

        pthread_mutex_lock(&mtx_colas_ready[i]);
        if (!queue_is_empty(colas_ready[i]))
        {
            pcb_encontrado = (t_pcb*)queue_pop(colas_ready[i]);
            pthread_mutex_unlock(&mtx_colas_ready[i]);
            break;
        }
        else{
            pthread_mutex_unlock(&mtx_colas_ready[i]);
        }

        i++;
    }
    return pcb_encontrado;
}

void buscar_peor_prioridad_CMN(void* elemento)
{
    t_cpu* cpu = (t_cpu*)elemento;
    pthread_mutex_lock(&cpu->mtx_cpu);
    if(cpu->estado == OCUPADO && cpu->proceso_actual != NULL)
    {
        pthread_mutex_lock(&mtx_peor_prioridad);
        if(cpu->proceso_actual->prioridad_actual > peor_prioridad_vista)
        {
            peor_prioridad_vista = cpu->proceso_actual->prioridad_actual;
            cpu_candidata_desalojo = cpu;
        }
        pthread_mutex_unlock(&mtx_peor_prioridad);
    }
    pthread_mutex_unlock(&cpu->mtx_cpu);
}


void evaluar_desalojo_por_prioridad(t_pcb* proceso_entrante)
{
    if(strcmp(queue_preemption,"TRUE") != 0)
    {
        return;
    }

    pthread_mutex_lock(&mtx_peor_prioridad);
    peor_prioridad_vista = proceso_entrante->prioridad_actual;
    pthread_mutex_unlock(&mtx_peor_prioridad);

    pthread_mutex_lock(&mtx_cpus);
    
    cpu_candidata_desalojo = NULL; //es global

    list_iterate(cpus_conectadas, buscar_peor_prioridad_CMN); //recorrer todas las CPUs y ninguna tenía peor prioridad que el proceso entrante
    

    if(cpu_candidata_desalojo != NULL){

        pthread_mutex_lock(&cpu_candidata_desalojo->mtx_cpu);

        t_pcb* proceso_desalojado = cpu_candidata_desalojo->proceso_actual;
        
        if(proceso_desalojado != NULL){

            pthread_mutex_lock(&proceso_desalojado->mtx_pcb);
            uint32_t pid_del_desalojado = proceso_desalojado->pid;
            uint8_t prioridad_del_desalojado = proceso_desalojado->prioridad_actual;
            pthread_mutex_unlock(&proceso_desalojado->mtx_pcb);
            
            pthread_mutex_lock(&proceso_entrante->mtx_pcb);
            uint32_t pid_del_entrante = proceso_entrante->pid;
            uint8_t prioridad_del_entrante = proceso_entrante->prioridad_actual;
            pthread_mutex_unlock(&proceso_entrante->mtx_pcb);

            log_info(logger,"## (%u) Prioridad: %d - Desalojado por cola mas prioritaria por el proceso %u con prioridad %d",
                    pid_del_desalojado,
                    prioridad_del_desalojado,
                    pid_del_entrante,
                    prioridad_del_entrante);
            
            cancelar_quantum_sin_mutex(cpu_candidata_desalojo);
            enviar_interrupcion(cpu_candidata_desalojo,DESALOJAR_POR_PRIORIDAD);
        }
        pthread_mutex_unlock(&cpu_candidata_desalojo->mtx_cpu);
    }  
    pthread_mutex_unlock(&mtx_cpus);
}

estados_t cambiar_estado(t_pcb* proceso, estados_t nuevo_estado)
{
    pthread_mutex_lock(&(proceso->mtx_pcb));
    estados_t estado_anterior = proceso->estado;
    proceso->estado = nuevo_estado;
    pthread_mutex_unlock(&(proceso->mtx_pcb));
    
    return estado_anterior;
}