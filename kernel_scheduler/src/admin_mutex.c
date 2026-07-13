#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
#include "../../utils/include/utils.h"
#include "../include/estructuras.h"
#include "../include/evaluaciones.h"

t_list* l_mutex_syscall;

void mutex_create(t_mutex* pedido){
    log_debug(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", pedido->proceso_actual->pid, pedido->nombre);
    
    pthread_mutex_lock(&mtx_mutex);
    t_mutex *mutex_existente = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    pthread_mutex_unlock(&mtx_mutex);
    if(mutex_existente==NULL){
        log_debug(logger,"Creando mutex pedido...");
        t_mutex* nuevo_mutex = malloc(sizeof(t_mutex));
        memset(nuevo_mutex, 0, sizeof(t_mutex));
        nuevo_mutex->nombre = malloc(strlen(pedido->nombre)+1);
        strcpy(nuevo_mutex->nombre, pedido->nombre);
        nuevo_mutex->habilitado = true;
        nuevo_mutex->bloqueados = queue_create();
        
        pthread_mutex_lock(&mtx_mutex);
        list_add(lista_global_mutex, nuevo_mutex);
        pthread_mutex_unlock(&mtx_mutex);
    }else{
        log_warning(logger,"Nombre del mutex \"%s\" ya existe, cree otro",pedido->nombre);
    }
    

    free(pedido);
}

void mutex_lock(t_mutex* pedido){
    
    //validamos el mutex
    pthread_mutex_lock(&mtx_mutex); //bloqueado (1)
    log_debug(logger,"Validando mutex pedido: \"%s\"...",pedido->nombre);
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    if(mutex_requerido==NULL){
        pthread_mutex_unlock(&mtx_mutex); //desbloqueamos (1)
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }else{
        log_debug(logger,"Validación aprobada: \"%s\" ",mutex_requerido->nombre);
    }

    //seguimos el flujo
    if(!mutex_requerido->habilitado){ //si el mutex no esta habilitado -> esta siendo usado -> lo bloqueamos el proceso -> ya no esta en ejecucion
        log_debug(logger,"Mutex ocupado, se bloquea al proceso %d",pedido->proceso_actual->pid);
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_solicitante = extraer_elemento(l_exec,por_pid,&(pedido->proceso_actual->pid));
        pthread_mutex_unlock(&mtx_exec);

        pedido->proceso_actual->estado = BLOCK;

        queue_push(mutex_requerido->bloqueados,pedido->proceso_actual);
        //para herencia prioridades
        t_pcb *proceso_del_mutex = mutex_requerido->proceso_actual;
        aplicar_herencia_prioridades(proceso_del_mutex,pedido->proceso_actual);
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)

    }else{
        
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_solicitante = extraer_elemento(l_exec,por_pid,&pedido->proceso_actual->pid);
        pthread_mutex_unlock(&mtx_exec);
        log_debug(logger,"Mutex libre, proceso a asignar %d",proceso_solicitante->pid);

        //deshabilitamos y despachamos proceso
        mutex_requerido->habilitado=false; //no mando interrupcion xq quiero que la cpu siga ejecutando el proceso y para eso no le mando ninguna interrupcion
        mutex_requerido->proceso_actual = proceso_solicitante;
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)
        log_info(logger, "## (%d) Toma el mutex %s", pedido->proceso_actual->pid, mutex_requerido->nombre);
        pasar_a_ready(proceso_solicitante);
    }
}


void mutex_unlock(t_mutex* pedido){
    //validamos el mutex
    log_debug(logger,"Validando mutex pedido: \"%s\"...",pedido->nombre);
    pthread_mutex_lock(&mtx_mutex); //bloqueo (1)
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    
    if(mutex_requerido==NULL){
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }else{
        log_debug(logger,"Validación aprobada: \"%s\" ",mutex_requerido->nombre);
    }

    //seguimos el flujo
    
    bool no_hay_bloqueados = queue_is_empty(mutex_requerido->bloqueados);    
    pasar_a_ready(mutex_requerido->proceso_actual); //como le hizo unlock lo paso a ready al proceso_mutex
    
    if(no_hay_bloqueados){
        log_info(logger, "## (%d) Libera el mutex %s", mutex_requerido->proceso_actual->pid, mutex_requerido->nombre);
        mutex_requerido->habilitado=true;
        mutex_requerido->proceso_actual=NULL;
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
    }else{ //si hay algun bloqueado
        
        t_pcb *proceso_actual_del_mutex = mutex_requerido->proceso_actual;
        bool proc_cambio_prioridad_antes = proceso_actual_del_mutex->prioridad_original_reservada != -1;
        
        if(proc_cambio_prioridad_antes){
            //restauramos su prioridad
            cambiar_prioridad(proceso_actual_del_mutex,proceso_actual_del_mutex->prioridad_original_reservada); 
            proceso_actual_del_mutex->prioridad_original_reservada = -1;
        }

        //asignaremos al prox solicitante el mutex
        t_pcb *proceso_solicitante = queue_pop(mutex_requerido->bloqueados);
        //evaluamos si este solicitante tiene una mayor prioridad o hay algun otro p/luego aplicar herencia
        t_pcb *proceso_mayor_prioridad = proc_prioridad_maxima(mutex_requerido);
        
        aplicar_herencia_prioridades(proceso_solicitante,proceso_mayor_prioridad);

        //deshabilitamos y despachamos proceso
        mutex_requerido->habilitado=false;
        mutex_requerido->proceso_actual=proceso_solicitante;
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
        log_info(logger, "## (%d) Toma el mutex %s", proceso_solicitante->pid, mutex_requerido->nombre);
        pasar_a_ready(proceso_solicitante);
        
    }
    
}

            
void aplicar_herencia_prioridades(t_pcb *proceso_del_mutex, t_pcb *proceso_solicitante){
    log_debug(logger,"Aplicando herencia de prioridades...");
    if(proceso_solicitante->prioridad_actual < proceso_del_mutex->prioridad_actual ){  //si solicitante es mayor prioridad   
            guardar_prioridad_original(proceso_del_mutex);   
            cambiar_prioridad(proceso_del_mutex,proceso_solicitante->prioridad_actual);
    } else{
        log_debug(logger,"Resultado de aplicacion herencia: proceso_del_mutex %d no cambia su prioridad",proceso_del_mutex->pid);
    }
}

void cambiar_prioridad(t_pcb *proceso_actual, uint8_t prioridad_nueva){
    uint8_t prioridad_anterior = proceso_actual->prioridad_actual;    
    proceso_actual->prioridad_actual = prioridad_nueva; //dinamico xq siempre me quiero quedar con la prioridad mas importante
        log_info(logger,"## %d Cambio de prioridad: %d - %d",
                    proceso_actual->pid,
                    prioridad_anterior,
                    proceso_actual->prioridad_actual
        );
}

void guardar_prioridad_original(t_pcb *proceso){
    if(proceso->prioridad_original_reservada==-1){
        log_debug(logger,"Primera vez que se aplica herencia al proceso %d, guardamos su prioridad",proceso->pid);
        proceso->prioridad_original_reservada = proceso->prioridad_actual; //para no perder su prioridad original
    }
}


