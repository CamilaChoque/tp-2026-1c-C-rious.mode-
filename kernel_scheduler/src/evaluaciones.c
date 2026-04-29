#include "../include/evaluaciones.h"

bool es_io_sleep(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->trabajo_externo==IO_SLEEP;
}
bool es_io_stdin(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->trabajo_externo==IO_STDIN;
}
bool es_io_stdout(void* arg){
    t_pcb* pcb= (t_pcb*)arg;
    return pcb->trabajo_externo==IO_STDOUT;
}

bool esta_disponible_cpu(void* arg){
    t_cpu* cpu = (t_cpu*)arg;
    return cpu->estado==LIBRE;
}
bool esta_disponible_io(void* arg){
    t_io* io = (t_io*)arg;
    return io->estado==LIBRE;
}

