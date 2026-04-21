#include <../include/planificacion.h>

t_queue* q_new; //implementarlo en una funcion con queue_create();
t_queue* q_ready;
t_queue* q_execute;
t_queue* q_block;
t_queue* q_susp_block;
t_queue* q_ready;
t_queue* q_exit;

void pasar_a_ready(pcb_t* proceso){
    proceso->estado=READY;
    queue_push(q_ready,proceso);
}
