#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
#include "../../utils/include/utils.h"
#include "../include/estructuras.h"
#include "../include/evaluaciones.h"

t_list* l_mutex_syscall;

void mutex_create(t_mutex* pedido){
    log_info(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", pedido->proceso_actual->pid, pedido->nombre);
    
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
    
    //validamos el mutex
    pthread_mutex_lock(&mtx_mutex); //bloqueado (1)
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    if(mutex_requerido==NULL){
        pthread_mutex_unlock(&mtx_mutex); //desbloqueamos (1)
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }
    if(!mutex_requerido->habilitado){ //bloqueamos el proceso -> ya no esta en ejecucion
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_solicitante = extraer_elemento(l_exec,por_pid,&pedido->proceso_actual->pid);
        pthread_mutex_unlock(&mtx_exec);

        proceso_solicitante->estado = BLOCK;

        queue_push(mutex_requerido->bloqueados,proceso_solicitante);
        //para herencia prioridades
        t_pcb *proceso_del_mutex = mutex_requerido->proceso_actual;
        aplicar_herencia_prioridades(proceso_del_mutex,proceso_solicitante);

        pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)

        pthread_mutex_lock(&mtx_cpus);
        t_cpu *cpu_trabajando = obtener_elemento(cpus_conectadas,por_pid_en_cpu,&pedido->proceso_actual->pid);
        
        if(cpu_trabajando != NULL)
        {
            cancelar_quantum(cpu_trabajando);
            // enviar_interrupcion(cpu_trabajando,INTERRUPCION); //xq bloqueado significa dejar de trabajar - esta INTERRUPCION es para que suelte al proces
        }
        pthread_mutex_unlock(&mtx_cpus);
    }else{
        pthread_mutex_lock(&mtx_exec);
        t_pcb *proceso_solicitante = extraer_elemento(l_exec,por_pid,&pedido->proceso_actual->pid);
        pthread_mutex_unlock(&mtx_exec);

        mutex_requerido->habilitado=false; //no mando interrupcion xq quiero que la cpu siga ejecutando el proceso y para eso no le mando ninguna interrupcion
        mutex_requerido->proceso_actual = proceso_solicitante;
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo (1)

        log_info(logger, "## (%d) Toma el mutex %s", pedido->proceso_actual->pid, mutex_requerido->nombre);
        pasar_a_ready(proceso_solicitante);
    }
}



void aplicar_herencia_prioridades(t_pcb *proceso_del_mutex, t_pcb *proceso_solicitante){
    
    uint8_t prioridad_mutex = proceso_del_mutex->prioridad_actual;
    uint8_t prioridad_entrante = proceso_solicitante->prioridad_actual;
    bool solicitante_es_mayor_prioridad = prioridad_entrante < prioridad_mutex;
    
    if(solicitante_es_mayor_prioridad){        
            uint8_t prioridad_anterior = prioridad_mutex;
            guardar_prioridad_original(proceso_del_mutex);
            
            prioridad_mutex = prioridad_entrante; //dinamico xq siempre me quiero quedar con la prioridad mas importante
                log_info(logger,"## %d Cambio de prioridad: %d - %d",
                         proceso_del_mutex->pid,
                         prioridad_anterior,
                         prioridad_mutex
                );
    } else{
        log_debug(logger,"Resultado de aplicacion herencia: proceso_del_mutex %d no cambia su prioridad",proceso_del_mutex->pid);
    }
}

void guardar_prioridad_original(t_pcb *proceso){
    if(proceso->prioridad_original_reservada==-1){
        proceso->prioridad_original_reservada = proceso->prioridad_actual; //para no perder su prioridad original
    }
}

void mutex_unlock(t_mutex* pedido){
    //validamos el mutex
    pthread_mutex_lock(&mtx_mutex); //bloqueo (1)
    t_mutex *mutex_requerido = obtener_elemento(lista_global_mutex,por_mutex,pedido->nombre);
    
    if(mutex_requerido==NULL){
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
        log_warning(logger,"Mutex \"%s\" solicitado no existe",pedido->nombre);
        return;
    }

    bool no_hay_bloqueados = list_is_empty(mutex_requerido->bloqueados);    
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
            uint8_t prioridad_anterior = proceso_actual_del_mutex->prioridad_actual;
            uint8_t prioridad_original = proceso_actual_del_mutex->prioridad_original_reservada;

            proceso_actual_del_mutex->prioridad_actual = prioridad_original;
            proceso_actual_del_mutex->prioridad_original_reservada = -1;

        log_info(logger, "## %d cambio de prioridad: %d - %d", 
                proceso_actual_del_mutex->pid,
                prioridad_anterior,
                proceso_actual_del_mutex->prioridad_actual);
        }

        //asignaremos al prox solicitante el mutex
        t_pcb *proceso_solicitante = queue_pop(mutex_requerido->bloqueados);
        
        //evaluamos si este solicitante tiene una mayor prioridad o hay algun otro p/luego aplicar herencia
        t_pcb *proceso_mayor_prioridad = proc_prioridad_maxima(mutex_requerido);
        
        aplicar_herencia_prioridades(proceso_solicitante,proceso_mayor_prioridad);
        bool hay_otro_mas_prioritario = proceso_solicitante->prioridad_actual>prioridad_maxima;
        if(hay_otro_mas_prioritario){ 
            uint8_t prioridad_anterior = proceso_solicitante->prioridad_actual;
            proceso_solicitante->prioridad_original_reservada=proceso_solicitante->prioridad_actual;
            proceso_solicitante->prioridad_actual = prioridad_maxima_de_lista;
            log_info(logger, "## %d retomó su prioridad: %d - %d", 
                proceso_solicitante->pid,
                prioridad_anterior,
                prioridad_maxima);
        }

        mutex_requerido->habilitado=false;
        mutex_requerido->proceso_actual=proceso_obtenido;

        pasar_a_ready(proceso_obtenido);
        pthread_mutex_unlock(&mtx_mutex); //desbloqueo(1)
        
    }
    
}

