#ifndef PROCESOS_H
#define PROCESOS_H

/*#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"
#include "structs_kernel_memory.h"
*/
#include "kernel_memory.h"

t_list *obtener_lista_de_instrucciones(char *path_relativo, char *basepath);
FILE *validar_y_abrir_archivo(char *path_completo);
char *concatenar_paths(char *path_relativo, char *basepath);
t_list *agregar_a_lista_con_archivo(FILE *archivo);
t_pcb_memoria *crear_proceso(uint32_t pid, char *path, char *directorio, t_log *logger);
t_pcb_memoria *buscar_en_lista_por_pid(t_list *lista_procesos, uint32_t pid_buscado);
t_contexto *armar_contexto_con_pcb(t_pcb_memoria *pcb);
void destruir_proceso(t_pcb_memoria *pcb);
void enviar_contexto(int socket_cpu, t_contexto *contexto);
void liberar_segmento(segmento_t* segmento);

cpu_t* inicializar_cpu(uint32_t id, int socket);
void monitor_agregar_cpu_a_lista (cpu_t* cpu);
void monitor_eliminar_cpu_de_lista(cpu_t* cpu);


#endif