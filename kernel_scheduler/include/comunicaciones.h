#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_



//sector donde estos metodos son usado por mas de un handler
void enviar_IO(op_code operacion, t_pcb* proceso);
void enviar_KM(op_code operacion, void *arg);

void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso);
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion);
void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
#endif