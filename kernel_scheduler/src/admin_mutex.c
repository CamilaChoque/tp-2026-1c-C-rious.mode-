#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
t_list* l_mutex_syscall;

void mutex_create(char* nombre_recibido,t_pcb* proceso){
    log_info(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", proceso->pid, nombre_recibido);
    t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
    nuevo_mutex->nombre = malloc(strlen(nombre_recibido)+1);

    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_existente = obtener_elemento(lista_global_mutex,por_mutex,nombre_recibido);
    pthread_mutex_unlock(&mtx_mutex);
    if(mutex_existente==NULL){
        strcpy(nuevo_mutex->nombre, nombre_recibido);
        nuevo_mutex->habilitado = true;
        nuevo_mutex->bloqueados = list_create();
        
        pthread_mutex_lock(&mtx_mutex);
        list_add(lista_global_mutex, nuevo_mutex);
        pthread_mutex_unlock(&mtx_mutex);
    }else{
        log_warning(logger,"Nombre del mutex "%s" ya existe, cree otro",nombre_recibido);
    }
    

    free(nombre_recibido);
}
void mutex_lock(t_mutex* pedido){
    //peticion de bloqueo a un mutex existente -> lo buscamos de la lista
    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    pthread_mutex_unlock(&mtx_mutex);
    if(!mutex_requerido->habilitado){
        //bloqueamos el proceso -> ya no esta en ejecucion
        t_cpu *cpu_trabajando = obtener_elemento(cpus_conectadas,por_pid_en_cpu,pedido->pid_duenio);
        cancelar_quantum(cpu_trabajando->socket);
        
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_obtenido = extraer_elemento(l_exec,por_pid,pedido->pid_duenio);
        pthread_mutex_unlock(&mtx_exec);

        list_add(mutex_requerido->bloqueados,proceso_obtenido);
        enviar_interrupcion(cpu_trabajando,INTERRUPCION); //xq bloqueado significa dejar de trabajar
    }else{
        mutex_requerido->habilitado=false; //no mando interrupcion xq quiero que la cpu siga ejecutando el proceso y para eso no le mando ninguna interrupcion
        mutex_requerido->pid_duenio=pedido->pid_duenio;
        log_info(logger, "## (%d) Toma el mutex %s", pedido->pid_duenio, mutex->nombre);
        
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
