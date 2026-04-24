#ifndef PROCESOS_H
#define PROCESOS_H

#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"
#include <sys/stat.h>
//deberia estar en utils

//el struct de registros esta en contexto.h

typedef struct {
    uint32_t pc;
    char* instruccion;
} t_instruccion;


typedef struct {
    uint32_t pid;
    t_registros *registros; //duda: Por que seria puntero?
    t_list* instrucciones;
    //aca iria luego la tabla de segmentos
} t_pcb_kernel_memory;

void obtener_path_handler(t_buffer *buffer, char* basepath);
t_list* obtener_instrucciones(char* path_relativo, char* basepath);
FILE* validar_y_abrir_archivo(char *path_completo);
char* concatenar_paths(char* path_relativo, char* basepath);
t_list* agregar_a_lista_con_archivo (FILE *archivo);
//tengo que solucionar la entrega de la variable basepath, para no tener que mandarla siempre
void atender_recepcion_paquetes(int socket_cliente, char* basepath);

#endif