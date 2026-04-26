#ifndef PROCESOS_H
#define PROCESOS_H

/*#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"
#include "structs_kernel_memory.h"
*/
#include "../include/kernel_memory.h"
#include <sys/stat.h> //deberia estar en utils


void obtener_path_handler(int socket_cliente, t_buffer *buffer, char* basepath, t_list* lista_de_procesos, t_log* logger);
void obtener_contexto_handler (int socket_cliente, t_buffer *buffer, t_list* lista_de_procesos);
t_list* obtener_lista_de_instrucciones(char* path_relativo, char* basepath);
FILE* validar_y_abrir_archivo(char *path_completo);
char* concatenar_paths(char* path_relativo, char* basepath);
t_list* agregar_a_lista_con_archivo (FILE *archivo);
void atender_recepcion_paquetes(int socket_cliente);

#endif