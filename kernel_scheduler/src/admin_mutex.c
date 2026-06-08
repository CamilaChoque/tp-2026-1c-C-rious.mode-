#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
t_list* l_mutex_syscall;

void mutex_create(char* nombre_recibido,t_pcb* proceso){
    log_info(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", proceso->pid, nombre_recibido);
    t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
    nuevo_mutex->nombre = malloc(strlen(nombre_recibido)+1);
    strcpy(nuevo_mutex->nombre, nombre_recibido);

    nuevo_mutex->habilitado = true;
    nuevo_mutex->bloqueados = list_create();
    

    pthread_mutex_lock(&mtx_mutex);
    list_add(lista_global_mutex, nuevo_mutex);
    pthread_mutex_unlock(&mtx_mutex);

    free(nombre_recibido);
}
void mutex_lock(t_mutex* mutex, t_cpu* cpu){
    cpu->proceso_actual->uso_mutex=mutex->nombre;
    mutex_requerido->pid_duenio = mutex->pid_duenio;
    mutex_requerido->nombre = mutex->nombre;
    
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,mutex->nombre);
    

    if(!mutex->habilitado){
        cancelar_quantum(cpu->socket);
        //bloqueamos el proceso
        list_add(mutex->bloqueados,cpu->proceso_actual);
        enviar_interrupcion(cpu,INTERRUPCION); //xq bloqueado significa dejar de trabajar
    }else{
        mutex->habilitado=false; //no hago nada xq quiero que la cpu siga ejeuctando el proceso y para eso no le mando ninguna interrupcion
        mutex->proceso_asignado=cpu->proceso_actual;
        log_info(logger, "## (%d) Toma el mutex %s", cpu->proceso_actual->pid, mutex->nombre);
        
    }
}

void mutex_unlock(t_mutex* mutex){
    
    t_pcb* proceso = extraer_elemento(mutex->bloqueados,por_mutex,mutex); //mal xq el proceso de BLOQUEADOS se igualda por PID
    if(proceso==NULL){
        mutex->habilitado=true;
        log_info(logger, "## (%d) Libera el mutex %s", mutex->proceso_asignado->pid, mutex->nombre);
        mutex->proceso_asignado=NULL;
        
    }else{
        mutex->proceso_asignado=proceso;
        proceso->uso_mutex=mutex->nombre;
        pasar_a_ready(proceso);
    }
    
}
