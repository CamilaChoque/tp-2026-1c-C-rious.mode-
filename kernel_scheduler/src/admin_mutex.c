#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
t_list* l_mutex_syscall;

void mutex_create(t_mutex* pedido){
    log_info(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", pedido->pid_duenio, pedido->nombre);
    
    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_existente = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    pthread_mutex_unlock(&mtx_mutex);
    if(mutex_existente==NULL){
        t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
        nuevo_mutex->nombre = malloc(strlen(pedido->nombre)+1);
        strcpy(nuevo_mutex->nombre, pedido->nombre);
        nuevo_mutex->habilitado = true;
        nuevo_mutex->bloqueados = list_create();
        
        pthread_mutex_lock(&mtx_mutex);
        list_add(lista_global_mutex, nuevo_mutex);
        pthread_mutex_unlock(&mtx_mutex);
    }else{
        log_warning(logger,"Nombre del mutex \"%s\" ya existe, cree otro",pedido->nombre);
    }
    

    free(pedido);
}
void mutex_lock(t_mutex* pedido){
    //peticion de bloqueo a un mutex existente -> lo buscamos de la lista
    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    

    if(mutex_requerido==NULL){
        pthread_mutex_unlock(&mtx_mutex);
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }
    pthread_mutex_lock(&mtx_mutex);
    if(!mutex_requerido->habilitado){
    pthread_mutex_unlock(&mtx_mutex);
        //bloqueamos el proceso -> ya no esta en ejecucion
        pthread_mutex_lock(&mtx_cpus);
        t_cpu *cpu_trabajando = obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pedido->pid_duenio);
        pthread_mutex_unlock(&mtx_cpus);
        cancelar_quantum(cpu_trabajando->socket);
        
        
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_solicitante = extraer_elemento(l_exec,por_pid,&pedido->pid_duenio);
        pthread_mutex_unlock(&mtx_exec);
        proceso_solicitante->estado = BLOCK;
        pthread_mutex_lock(&mtx_mutex);
        list_add(mutex_requerido->bloqueados,proceso_solicitante);
        pthread_mutex_unlock(&mtx_mutex);
        
        /*proceso_del_mutex para hacer la prox condicion*/
        pthread_mutex_lock(&mtx_mutex);
        t_pcb *proceso_del_mutex = obtener_elemento(mutex_requerido->bloqueados,por_pid,mutex_requerido->pid_duenio);
        pthread_mutex_unlock(&mtx_mutex);
        
        //para herencia prioridades
        if(proceso_solicitante->prioridad < proceso_del_mutex->prioridad){
            proceso_del_mutex->prioridad_original_reservada = proceso_del_mutex->prioridad;
            proceso_del_mutex->prioridad = proceso_solicitante->prioridad;
        }

        enviar_interrupcion(cpu_trabajando,INTERRUPCION); //xq bloqueado significa dejar de trabajar - esta INTERRUPCION es para que suelte al proces
    }else{
        pthread_mutex_lock(&mtx_mutex);
        mutex_requerido->habilitado=false; //no mando interrupcion xq quiero que la cpu siga ejecutando el proceso y para eso no le mando ninguna interrupcion
        mutex_requerido->pid_duenio=pedido->pid_duenio;
        pthread_mutex_unlock(&mtx_mutex);
        log_info(logger, "## (%d) Toma el mutex %s", pedido->pid_duenio, mutex_requerido->nombre);
        
    }
}
/*
    p3
    p1 : le da su prioridad a p3
    p3 termina y se busca de su "prioridad" + busca_mismo_mutex hay alguien - 
        -- el primero que encuentra le cede su mutex 
        -- si no hay nadie entonces le cede al nro MENOR de todos que es de PRIORIDAD MAYOR
*/
void mutex_unlock(t_mutex* pedido){
    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    
    //Verificamos que el mutex exista
    if(mutex_requerido==NULL){
    pthread_mutex_unlock(&mtx_mutex);
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }
    pthread_mutex_lock(&mtx_mutex);
    bool no_hay_bloqueados = list_is_empty(mutex_requerido->bloqueados);
    pthread_mutex_unlock(&mtx_mutex);

    if(no_hay_bloqueados){
        pthread_mutex_lock(&mtx_mutex);
        mutex_requerido->habilitado=true;
        mutex_requerido->pid_duenio=-1;
        log_info(logger, "## (%d) Libera el mutex %s", mutex_requerido->pid_duenio, mutex_requerido->nombre);
        
        pthread_mutex_unlock(&mtx_mutex);
        
    }else{ //si hay algun bloqueado
        
        
        t_pcb *proceso_actual_del_mutex = mutex_requerido->proceso_actual;
        pthread_mutex_lock(&mtx_mutex);
        t_pcb* proceso_obtenido = extraer_elemento(mutex_requerido->bloqueados,por_prioridad,proceso_actual_del_mutex->prioridad);
        pthread_mutex_unlock(&mtx_mutex);
        if(proceso_obtenido==NULL){
            pthread_mutex_lock(&mtx_mutex);
            proceso_obtenido = list_get_minimum(mutex_requerido->bloqueados,mayor_prioridad); //mayor prioridad el quien tiene el menor nro
            pthread_mutex_unlock(&mtx_mutex);
        }
        proceso_actual_del_mutex->prioridad = proceso_actual_del_mutex->prioridad_original_reservada;
        proceso_actual_del_mutex->prioridad_original_reservada=-1;

        pthread_mutex_lock(&mtx_mutex);
        mutex_requerido->habilitado=false;
        mutex_requerido->proceso_actual=proceso_obtenido-;
        pthread_mutex_unlock(&mtx_mutex);

        proceso_obtenido->estado=READY;
        pasar_a_ready(proceso_obtenido);
        
    }
    
}
