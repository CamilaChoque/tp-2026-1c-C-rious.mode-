#ifndef INSTRUCCIONES_H_
#define INSTRUCCIONES_H_

#include <stdlib.h>
#include <commons/string.h>
#include <commons/collections/dictionary.h>
#include "../../utils/include/contexto.h"
#include "registros.h"
#include "mmu.h"

extern t_dictionary *g_diccionario_instrucciones;
extern t_registros *g_registros_cpu;

typedef enum
{
    INVALID = -1,
    NOOP,
    SET,
    MOV_IN,
    MOV_OUT,
    SUM,
    SUB,
    JNZ,
    COPY_MEM,
    I_MUTEX_CREATE,
    I_MUTEX_LOCK,
    I_MUTEX_UNLOCK,
    I_MEM_ALLOC,
    I_MEM_FREE,
    SLEEP,
    STDOUT,
    STDIN,
    INIT_PROC,
    I_EXIT
} t_instruccion;

typedef struct
{
    t_instruccion cod_instruccion;
    char **args;
} t_instruccion_deserializada;

void inicializar_diccionario_instrucciones();
t_instruccion obtener_instruccion_desde_string(char *instruccion_string);

// Instrucciones:
void ejecutar_noop(void);
void ejecutar_set(char *registro, char *valor);
void ejecutar_mov_in(char *registro_datos);
void ejecutar_mov_out(char *registro_datos);
void ejecutar_sum(char *registro_destino, char *registro_origen);
void ejecutar_sub(char *registro_destino, char *registro_origen);
void ejecutar_jnz(char *registro, char *nuevo_pc);
void ejecutar_copy_mem(char *registro_size);

#endif