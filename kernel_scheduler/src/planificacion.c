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

void pasar_a_exec(){
    //pcb_t* elegido = queue_pop(q_ready);


}
/*KS elige la 1er cpu disponible
hay disponible
cambiar estado pcb a EXEC
KS le manda el PID a cpu
no hay disponible → no cambia y hace un log

pasar_a_exit
cambiar estado pcb a EXIT
mandar a KM el op_code FINALIZAR_PROCESO
hacer free al pcb*/
