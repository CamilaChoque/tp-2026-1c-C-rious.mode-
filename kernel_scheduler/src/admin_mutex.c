#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
t_list* l_mutex_syscall;

void mutex_lock(t_syscall_mutex* mutex, t_cpu* cpu){
    cpu->proceso_actual->uso_mutex=mutex->nombre;
    if(mutex->valor==0){
        //bloqueamos el proceso
        pasar_a_block(mutex->proceso,cpu);
        enviar_interrupcion(cpu,INTERRUPCION); //xq bloqueado significa dejar de trabajar
    }else{
        mutex->valor=0; //no hago nada xq quiero que la cpu siga ejeuctando el proceso y para eso no le mando ninguna interrupcion
        mutex->proceso=cpu->proceso_actual;
        
    }
    
}

void mutex_unlock(t_syscall_mutex* mutex){
    
    t_pcb* proceso = extraer_elemento(l_block,por_mutex,mutex);
    if(proceso==NULL){
        mutex->valor=1;
        mutex->proceso=NULL;
    }else{
        mutex->proceso=proceso;
        proceso->uso_mutex=mutex->nombre;
        pasar_a_ready(proceso);
    }
    
}
