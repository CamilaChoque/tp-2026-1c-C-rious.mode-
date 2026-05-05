#include "../include/admin_mutex.h"
#include "../include/planificacion.h"
t_list* l_mutex_syscall;

void mutex_lock(t_syscall_mutex* mutex, t_cpu* cpu){
    
    if(mutex->valor==0){
        //bloqueamos el proceso
        pasar_a_block(mutex->proceso,cpu);
    }
    mutex->valor=0; //no hago nada xq quiero que la cpu siga ejeuctando el proceso y para eso no le mando ninguna interrupcion
}