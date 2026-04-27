#include <../include/evaluaciones.h>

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