#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
#include "../../utils/include/utils.h"
#include "../include/estructuras.h"
#include "../include/evaluaciones.h"


void mutex_create(t_mutex* pedido){
    pthread_mutex_lock(&pedido->proceso_actual->mtx_pcb);
    log_debug(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", pedido->proceso_actual->pid, pedido->nombre);
    pthread_mutex_unlock(&pedido->proceso_actual->mtx_pcb);
    
    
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
    

    free(pedido->nombre);
    free(pedido);
}

void mutex_lock(t_mutex* pedido){
    pthread_mutex_lock(&mtx_mutex); //bloqueo (1)
    t_mutex *mutex_requerido = existe_mutex(pedido);
    if(mutex_requerido!=NULL){
        
        t_pcb *proceso_solicitante = pedido->proceso_actual;
        if(!mutex_requerido->habilitado){ //si el mutex no esta habilitado -> esta siendo usado -> lo bloqueamos el proceso -> ya no esta en ejecucion
            
            pthread_mutex_lock(&pedido->proceso_actual->mtx_pcb);
            log_debug(logger,"Mutex ocupado, se bloquea al proceso %d",pedido->proceso_actual->pid);
            proceso_solicitante->estado = BLOCK;
            pthread_mutex_unlock(&pedido->proceso_actual->mtx_pcb);

            queue_push(mutex_requerido->bloqueados,proceso_solicitante);
            //para herencia prioridades
            t_pcb *proceso_del_mutex = mutex_requerido->proceso_actual;
            aplicar_herencia_prioridades(proceso_del_mutex,proceso_solicitante);
            pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)

        }else{ //mutex es libre
            
            pthread_mutex_lock(&proceso_solicitante->mtx_pcb);
            log_debug(logger,"Mutex libre, proceso a asignar %d",proceso_solicitante->pid);
            pthread_mutex_unlock(&proceso_solicitante->mtx_pcb);
            
            //deshabilitamos y despachamos proceso
            mutex_requerido->habilitado=false; //no mando interrupcion xq quiero que la cpu siga ejecutando el proceso y para eso no le mando ninguna interrupcion
            mutex_requerido->proceso_actual = proceso_solicitante;

            pthread_mutex_lock(&pedido->proceso_actual->mtx_pcb);
            uint32_t pid_solicitante = pedido->proceso_actual->pid;
            pthread_mutex_unlock(&pedido->proceso_actual->mtx_pcb);

            log_info(logger, "## (%d) Toma el mutex %s", pid_solicitante, mutex_requerido->nombre);
            pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)
            
            pasar_a_ready(proceso_solicitante);
        }

    }else{
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(2)
    }
    free(pedido->nombre);
    free(pedido);


}


void mutex_unlock(t_mutex* pedido){
    pthread_mutex_lock(&mtx_mutex); //bloqueo (1)
    t_mutex *mutex_requerido = existe_mutex(pedido);
    if(mutex_requerido!=NULL){
        
        bool no_hay_bloqueados = queue_is_empty(mutex_requerido->bloqueados);
        if(no_hay_bloqueados){
            pthread_mutex_lock(&mutex_requerido->proceso_actual->mtx_pcb);
            log_info(logger, "## (%d) Libera el Mutex %s", mutex_requerido->proceso_actual->pid, mutex_requerido->nombre);
            pthread_mutex_unlock(&mutex_requerido->proceso_actual->mtx_pcb);

            mutex_requerido->habilitado=true;
            mutex_requerido->proceso_actual=NULL;
            pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
        }else{ //si hay algun bloqueado
            
            t_pcb *proceso_actual_del_mutex = mutex_requerido->proceso_actual;
            if(proceso_actual_del_mutex!=NULL){

                pthread_mutex_lock(&proceso_actual_del_mutex->mtx_pcb);         
                log_info(logger, "## (%d) Libera el Mutex %s", proceso_actual_del_mutex->pid,mutex_requerido->nombre);
                pthread_mutex_unlock(&proceso_actual_del_mutex->mtx_pcb);

                pthread_mutex_lock(&proceso_actual_del_mutex->mtx_pcb);
                bool proc_cambio_prioridad_antes = proceso_actual_del_mutex->prioridad_original_reservada != -1;
                pthread_mutex_unlock(&proceso_actual_del_mutex->mtx_pcb);
                
                if(proc_cambio_prioridad_antes){
                    //restauramos su prioridad
                    cambiar_prioridad(proceso_actual_del_mutex,proceso_actual_del_mutex->prioridad_original_reservada); 
                    
                    pthread_mutex_lock(&proceso_actual_del_mutex->mtx_pcb);
                    proceso_actual_del_mutex->prioridad_original_reservada = -1;
                    pthread_mutex_unlock(&proceso_actual_del_mutex->mtx_pcb);
                    
                                
                }

                //asignaremos al prox solicitante el mutex
                t_pcb *proceso_solicitante = queue_pop(mutex_requerido->bloqueados); 
                //evaluamos si el de mas alta prioridad de BLOQUEADOS es de mayor prioridad que proceso_solicitante
                t_pcb *proceso_mayor_prioridad = proc_prioridad_maxima(mutex_requerido);
                if(proceso_mayor_prioridad!=NULL){ // como hice POP antes, si habia un elemento en la cola ahora hay cero -> aplico esta funcion
                    aplicar_herencia_prioridades(proceso_solicitante,proceso_mayor_prioridad);
                    
                }else{
                    log_debug(logger,"No hay procesos en la cola de bloqueados para analizar");
                }

                //deshabilitamos y despachamos proceso
                mutex_requerido->habilitado=false;
                mutex_requerido->proceso_actual=proceso_solicitante;
                
                pthread_mutex_lock(&proceso_solicitante->mtx_pcb);
                log_info(logger, "## (%d) Toma el mutex %s", proceso_solicitante->pid, mutex_requerido->nombre);
                pthread_mutex_unlock(&proceso_solicitante->mtx_pcb);

                pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
                
                pasar_a_ready(proceso_solicitante);
            }
            
            
        }

    }else{
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(2)
    }
    free(pedido->nombre);
    free(pedido);
}

            
void aplicar_herencia_prioridades(t_pcb *proceso_del_mutex, t_pcb *proceso_solicitante){

    pthread_mutex_lock(&proceso_solicitante->mtx_pcb);
    uint32_t prioridad_actual_solicitante = proceso_solicitante->prioridad_actual;
    pthread_mutex_unlock(&proceso_solicitante->mtx_pcb);
    pthread_mutex_lock(&proceso_del_mutex->mtx_pcb);
    uint32_t prioridad_actual_mutex = proceso_del_mutex->prioridad_actual;
    pthread_mutex_unlock(&proceso_del_mutex->mtx_pcb);

    if(prioridad_actual_solicitante<prioridad_actual_mutex){  //si solicitante es mayor prioridad   
        
        log_debug(logger,"Aplicando herencia de prioridades...");
        guardar_prioridad_original(proceso_del_mutex);   
        cambiar_prioridad(proceso_del_mutex,prioridad_actual_solicitante);
    } else{
        pthread_mutex_lock(&proceso_del_mutex->mtx_pcb);
        log_debug(logger,"Resultado de aplicacion herencia: proceso_del_mutex %d no cambia su prioridad",proceso_del_mutex->pid);
        pthread_mutex_unlock(&proceso_del_mutex->mtx_pcb);
    }
}

void cambiar_prioridad(t_pcb *proceso_actual, uint8_t prioridad_nueva){
    pthread_mutex_lock(&proceso_actual->mtx_pcb);
    uint8_t prioridad_anterior = proceso_actual->prioridad_actual;    
    proceso_actual->prioridad_actual = prioridad_nueva; //dinamico xq siempre me quiero quedar con la prioridad mas importante
    
        log_info(logger,"## %d Cambio de prioridad: %d - %d",
                    proceso_actual->pid,
                    prioridad_anterior,
                    proceso_actual->prioridad_actual
        );
    pthread_mutex_unlock(&proceso_actual->mtx_pcb);
}

void guardar_prioridad_original(t_pcb *proceso){
    pthread_mutex_lock(&proceso->mtx_pcb);
    bool no_cambio_su_prioridad = proceso->prioridad_original_reservada==-1;
    if(no_cambio_su_prioridad){
        
        log_debug(logger,"Primera vez que se aplica herencia al proceso %d, guardamos su prioridad",proceso->pid);
        proceso->prioridad_original_reservada = proceso->prioridad_actual; //para no perder su prioridad original
    }
    pthread_mutex_unlock(&proceso->mtx_pcb);
}


t_mutex *existe_mutex(t_mutex *pedido){ //validamos el mutex
    
    log_debug(logger,"Validando mutex pedido: \"%s\"...",pedido->nombre);
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    if(mutex_requerido==NULL){
        
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return NULL;
    }else{
        log_debug(logger,"Validación aprobada: \"%s\" ",mutex_requerido->nombre);
        
    }
    
    return mutex_requerido;
    
}