#include "../include/evaluaciones.h"
#include "../include/config_kernel_scheduler.h" 
#include "../include/comunicaciones.h"
// bool en_io_sleep(void* arg){
//     t_pcb* pcb= (t_pcb*)arg;
//     return pcb->peticion_externa==IO_SLEEP;
// }
// bool en_io_stdin(void* arg){
//     t_pcb* pcb= (t_pcb*)arg;
//     return pcb->peticion_externa==IO_STDIN;
// }
// bool en_io_stdout(void* arg){
//     t_pcb* pcb= (t_pcb*)arg;
//     return pcb->peticion_externa==IO_STDOUT;
// }

bool esta_disponible_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool disponibilidad = cpu->estado==LIBRE;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return disponibilidad;
}

bool esta_ocupada_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool disponibilidad = cpu->estado==OCUPADO;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return disponibilidad;
}

bool esta_desalojada_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool desalojado = cpu->desalojado;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return desalojado;
}


bool esta_disponible_io(void* arg){
    t_io* io = (t_io*)arg;
    return io->estado==LIBRE;
}

char* cod_op_a_string(op_code cod_op)
{
    switch(cod_op)
    {
        case SYSCALL_MUTEX_CREATE: return "SYSCALL_MUTEX_CREATE";
        case SYSCALL_MUTEX_UNLOCK: return "SYSCALL_MUTEX_UNLOCK";
        case SYSCALL_MUTEX_LOCK: return "SYSCALL_MUTEX_LOCK";
        case SYSCALL_MEM_ALLOC: return "SYSCALL_MEM_ALLOC";
        case SYSCALL_MEM_FREE: return "SYSCALL_MEM_FREE";
        case SYSCALL_IO_SLEEP:  return "SYSCALL_IO_SLEEP";
        case SYSCALL_IO_STDIN:  return "SYSCALL_IO_STDIN";
        case SYSCALL_IO_STDOUT: return "SYSCALL_IO_STDOUT";
        case IO_SLEEP:  return "IO_SLEEP";
        case IO_STDIN:  return "IO_STDIN";
        case IO_STDOUT: return "IO_STDOUT";
        case SYSCALL_EXIT:      return "SYSCALL_EXIT";
        case SYSCALL_INIT_PROC: return "SYSCALL_INIT_PROC";
        case FIN_IO:            return "FIN_IO";
        case PROCESO_DESALOJADO_COMPACTACION: return "PROCESO_DESALOJADO_COMPACTACION";
        case PROCESO_DESALOJADO_FIN_QUANTUM: return "PROCESO_DESALOJADO_FIN_QUANTUM";
        case PROCESO_DESALOJADO_CORRUPCION: return "PROCESO_DESALOJADO_CORRUPCION";
        case PROCESO_DESALOJADO_PRIORIDAD: return "PROCESO_DESALOJADO_PRIORIDAD";
        default:                return "DESCONOCIDO";
    }
}

char* estado_a_string(estados_t estado)
{
    char* nombres[] = {"NEW","READY","EXECUTE","BLOCK","SUSP_BLOCK","SUSP_READY","EXIT"};
    return nombres[estado];
}

void* extraer_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado){
    int indice = obtener_indice(lista,condicion,valor_buscado);
    if(indice!=-1){
        return list_remove(lista,indice);
    }else{
        return NULL;
    }
}
void* obtener_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado){
    int indice = obtener_indice(lista,condicion,valor_buscado);
    if(indice!=-1){
        return list_get(lista,indice);
    }else{
        return NULL;
    }
}

int obtener_indice(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado){
    for(int i = 0; i < list_size(lista); i++) {
        void* elemento = list_get(lista, i);
        if(condicion(elemento,valor_buscado)) {
            return i;
        }
    }
    return -1;
}

bool por_operacion_no_atendida(void* arg1, void* arg2){
    t_pcb* proceso = (t_pcb*)arg1;
    op_code operacion = *(op_code*)arg2;
    return (proceso->peticion_externa==operacion) && (!proceso->consumiendo_io);
}
bool por_mutex(void* arg1, void* arg2){
    t_mutex* mutex = (t_mutex*)arg1;
    char* nombre_mutex = (char*)arg2;
    
    if (mutex == NULL || mutex->nombre == NULL || nombre_mutex==NULL) {
        return false;
    }
    return strcmp(nombre_mutex, mutex->nombre) == 0;
}
bool por_pid(void* arg1,void* arg2){
    t_pcb* proceso = (t_pcb*)arg1;
    uint32_t pid_buscado = *(uint32_t*)arg2;
    return proceso->pid==pid_buscado;
}

// bool por_prioridad(void* arg1,void* arg2){
//     t_pcb* proceso = (t_pcb*)arg1;
//     uint8_t prioridad_buscado = *(uint8_t*)arg2;
//     return proceso->prioridad_actual==prioridad_buscado;
// }
bool por_cpu(void* arg1, void* arg2){
    t_cpu* cpu = (t_cpu*)arg1;
    int socket_buscado = *(int*)arg2;
    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool coincidencia = cpu->socket==socket_buscado;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return coincidencia;
}

bool por_pid_en_cpu(void* arg1, void* arg2){
    t_cpu* cpu = (t_cpu*)arg1;
    uint32_t pid_buscado = *(uint32_t*)arg2;
    pthread_mutex_lock(&(cpu->mtx_cpu));
    if (cpu->proceso_actual == NULL) { // si no tiene proceso
        pthread_mutex_unlock(&(cpu->mtx_cpu));
        return false; 
    }
    bool coincidencia = cpu->proceso_actual->pid==pid_buscado;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return coincidencia;
}


bool por_estado_en_cpu(void* arg1,void* arg2){
    t_cpu* cpu = (t_cpu*)arg1;
    disponibilidad state = *(disponibilidad*)arg2;

    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool disponibilidad = cpu->estado==state;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return disponibilidad;
}

bool por_io(void* arg1, void* arg2){
    t_io* io = (t_io*)arg1;
    int socket_buscado = *(int*)arg2;
    return io->socket_fd==socket_buscado;
}

bool por_io_id(void* arg1, void* arg2){
    t_io* io = (t_io*)arg1;
    int id_buscado = *(int*)arg2;
    return io->tipo == id_buscado;
}

void* el_de_mayor_prioridad(void* a, void* b) {
    t_pcb *procesoA = (t_pcb*) a;
    t_pcb *procesoB = (t_pcb*) b;

    pthread_mutex_lock(&procesoA->mtx_pcb);
    uint8_t prioA = procesoA->prioridad_actual;
    pthread_mutex_unlock(&procesoA->mtx_pcb);

    pthread_mutex_lock(&procesoB->mtx_pcb);
    uint8_t prioB = procesoB->prioridad_actual;
    pthread_mutex_unlock(&procesoB->mtx_pcb);


    log_debug(logger,"Prueba: %d <= %d?",prioA,prioB);
    return (procesoA->prioridad_actual <= prioB) ? procesoA : procesoB;

}

bool es_mayor_prioridad(void* a, void* b) {
    t_pcb *procesoA = (t_pcb*) a;
    t_pcb *procesoB = (t_pcb*) b;
    log_debug(logger,"Prueba2: %d <= %d?",procesoA->prioridad_actual,procesoB->prioridad_actual);
    return procesoA->prioridad_actual <= procesoB->prioridad_actual;
}

t_list* filtrar_misma_prioridad(t_list* l_susp_ready, uint8_t prioridad) {
    t_list* resultado = list_create();
    t_list_iterator* lista = list_iterator_create(l_susp_ready);

    while (list_iterator_has_next(lista)) {
        t_pcb* proceso = (t_pcb*) list_iterator_next(lista);
        
        if (proceso->prioridad_actual == prioridad) {
            list_add(resultado, proceso);
        }
    }
    list_iterator_destroy(lista);
    return resultado;
}

bool no_fue_evaluado(void* arg) {
    t_pcb* proceso = (t_pcb*) arg;

    for (int i = 0; i < list_size(pid_susp_evaluados); i++) {
        uint32_t pid_evaluado = *(uint32_t*) list_get(pid_susp_evaluados, i);
        
        if (pid_evaluado == proceso->pid) {
            return false; 
        }
    }
    return true;
}

void* max_time_suspension(void* a, void* b) {
    t_pcb* procesoA = (t_pcb*) a;
    t_pcb* procesoB = (t_pcb*) b;
    
    return procesoA->tiempo_total_suspension >= procesoB->tiempo_total_suspension ? procesoA : procesoB;
}


bool cpu_ocupada_no_causante(void* arg){ 
    t_cpu *cpu = (t_cpu*)arg; 
    return esta_ocupada_cpu(cpu) && !es_causante_compactacion(cpu);
}
bool es_causante_compactacion(void* arg){
    t_cpu *cpu = (t_cpu*)arg;

    pthread_mutex_lock(&(cpu->mtx_cpu));
    bool es_causante = cpu->causante_compactacion;
    pthread_mutex_unlock(&(cpu->mtx_cpu));
    return es_causante;
}

void fin_por_bsod(void* arg){
    //al liberar el pcb, se libera todos los datos asociados al proceso, no necesitas llamar a pasar_a_exit
        //EL path_instrucciones es lo ultimo que se crea a partir del proceso pero que no pertenecia al pcb y por lo que es necesario liberarlo especificamente
        //Debido a la urgencia del BSOD, no podes usar pasar_a_exit porque realiza pasos innecesarios, como por ejemplo la preparacion del CPU.
    
    t_pcb *pcb = (t_pcb*) arg;
    if (pcb != NULL) {

        log_info(logger, "## (%d) finalizó su ejecución con motivo de Blue Screen of Death",pcb->pid); //Aca hardcodee el motivo porque no sabia que iba

        pthread_mutex_lock(&pcb->mtx_pcb);        
        if(pcb->path_instrucciones != NULL)
        {
            free(pcb->path_instrucciones);
        }
        if (pcb->contexto_io != NULL) {
            if (pcb->peticion_externa == IO_STDOUT) {
                t_pedido_io_stdout *pedido = (t_pedido_io_stdout *)pcb->contexto_io;
                if (pedido->bytes != NULL) {
                    free(pedido->bytes);
                }
            }
            
            free(pcb->contexto_io);
            pcb->contexto_io = NULL;
        }
        pthread_mutex_unlock(&pcb->mtx_pcb);
        pthread_mutex_destroy(&(pcb->mtx_pcb));
        free(pcb);
    }
}

void fin_por_programa(void* arg){
    
    destruir_pcb(arg,"fin programa derrepente");
}

void destruir_pcb(void* arg, char* motivo){
    t_pcb *pcb = (t_pcb*) arg;
    if (pcb != NULL) {

        log_debug(logger, "## (%d) finalizó su ejecución con motivo de %s",pcb->pid,motivo); //Aca hardcodee el motivo porque no sabia que iba

        pthread_mutex_lock(&pcb->mtx_pcb);
        if(pcb->path_instrucciones != NULL)
        {
            free(pcb->path_instrucciones);
        }
        if (pcb->contexto_io != NULL) {
            if (pcb->peticion_externa == IO_STDOUT) {
                t_pedido_io_stdout *pedido = (t_pedido_io_stdout *)pcb->contexto_io;
                if (pedido->bytes != NULL) {
                    free(pedido->bytes);
                }
            }
            
            free(pcb->contexto_io);
            pcb->contexto_io = NULL;
        }
        pthread_mutex_unlock(&pcb->mtx_pcb);
        
        pthread_mutex_destroy(&(pcb->mtx_pcb));
        free(pcb);
    }
}

t_pcb* proc_prioridad_maxima(t_mutex *mutex_requerido){
    
    //t_pcb* proceso_prioritario = (t_pcb*)list_get_minimum(mutex_requerido->bloqueados,mayor_prioridad);
    
    bool no_hay_bloqueados = queue_is_empty(mutex_requerido->bloqueados);
    
    if (no_hay_bloqueados) {
        return NULL;
    }
    t_list* lista_clonada = list_duplicate(mutex_requerido->bloqueados->elements);

    list_sort(lista_clonada, es_mayor_prioridad);

    t_pcb* proceso_prioritario = list_get(lista_clonada, 0);

    list_destroy(lista_clonada);
    return proceso_prioritario;
}


void cancelar_hilo_cpu(void* arg) {
    t_cpu* cpu = (t_cpu*) arg;
    pthread_join(cpu->hilo_propio, NULL);
};

void cancelar_hilo_io(void* arg) {
    t_io* io = (t_io*) arg;
    pthread_join(io->hilo_propio, NULL);
};