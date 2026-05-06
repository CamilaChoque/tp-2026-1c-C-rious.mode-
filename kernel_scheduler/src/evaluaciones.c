#include "../include/evaluaciones.h"

bool en_io_sleep(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->peticion_externa==IO_SLEEP;
}
bool en_io_stdin(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->peticion_externa==IO_STDIN;
}
bool en_io_stdout(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->peticion_externa==IO_STDOUT;
}

bool esta_disponible_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    return cpu->estado==LIBRE;
}
bool esta_disponible_io(void* arg){
    t_io* io = (t_io*)arg;
    return io->estado==LIBRE;
}

char* cod_op_a_string(op_code cod_op)
{
    switch(cod_op)
    {
        case SYSCALL_IO_SLEEP:  return "SYSCALL_IO_SLEEP";
        case SYSCALL_IO_STDIN:  return "SYSCALL_IO_STDIN";
        case SYSCALL_IO_STDOUT: return "SYSCALL_IO_STDOUT";
        case SYSCALL_EXIT:      return "SYSCALL_EXIT";
        case SYSCALL_INIT_PROC: return "SYSCALL_INIT_PROC";
        case FIN_IO:            return "FIN_IO";
        case PROCESO_DESALOJADO: return "PROCESO_DESALOJADO";
        default:                return "DESCONOCIDO";
    }
}

char* estado_a_string(estados_t estado)
{
    char* nombres[] = {"NEW","READY","EXECUTE","BLOCK","SUSP_BLOCK","SUSP_READY","EXIT"};
    return nombres[estado];
}

bool socket_cpu_encontrado(void* p){
    t_cpu* cpu = (t_cpu*)p;
    return cpu->socket == socket_a_buscar;
}
t_cpu* extraer_cpu(t_list* lista, int socket_buscado) { //mtx_cpu
    t_cpu* cpu_encontrado = NULL;
    
    pthread_mutex_lock(&mtx_cpus);
    
    for(int i = 0; i < list_size(lista); i++) {
        t_cpu* cpu_actual = list_get(lista, i);
        if(cpu_actual->socket == socket_buscado) {
            cpu_encontrado = list_remove(lista, i);
            break; 
        }
    }
    pthread_mutex_unlock(&mtx_cpus);
    return cpu_encontrado;
}


t_pcb* extraer_proceso_por_pid(t_list* lista, int pid_buscado, pthread_mutex_t* mutex) {
    t_pcb* proceso_encontrado = NULL;
    
    pthread_mutex_lock(mutex);
    
    for(int i = 0; i < list_size(lista); i++) {
        t_pcb* pcb_actual = list_get(lista, i);
        if(pcb_actual->pid == pid_buscado) {
            proceso_encontrado = list_remove(lista, i);
            break; 
        }
    }
    pthread_mutex_unlock(mutex);
    return proceso_encontrado;
}

t_pcb* extraer_proceso_por_operacion(op_code operacion) {
    t_pcb* proceso_encontrado = NULL;
    
    pthread_mutex_lock(&mtx_block);
    
    for(int i = 0; i < list_size(l_block); i++) {
        t_pcb* pcb_actual = list_get(l_block, i);
        if(pcb_actual->peticion_externa == operacion) {
            proceso_encontrado = list_remove(l_block, i);
            break; 
        }
    }
    pthread_mutex_unlock(&mtx_block);
    return proceso_encontrado;
}

t_pcb* extraer_proceso_por_mutex(t_syscall_mutex mutex) {
    t_pcb* proceso_encontrado = NULL;
    
    pthread_mutex_lock(&mtx_block);
    
    for(int i = 0; i < list_size(l_block); i++) {
        t_pcb* pcb_actual = list_get(l_block, i);
        if(strcmp(pcb_actual.uso_mutex,mutex.nombre)==0) {
            proceso_encontrado = list_remove(l_block, i);
            break; 
        }
    }
    pthread_mutex_unlock(&mtx_block);
    return proceso_encontrado;
}