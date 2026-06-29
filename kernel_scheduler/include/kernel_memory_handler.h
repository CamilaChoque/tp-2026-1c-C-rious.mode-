#ifndef KERNEL_MEMORY_HANDLER_H_
#define KERNEL_MEMORY_HANDLER_H_

void *atender_memoria(void *arg);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void iniciar_detencion_cpu(void (*operacion)(void*));
void evaluar_el_siguiente_desuspendido();
void finalizar_procesos();

#endif