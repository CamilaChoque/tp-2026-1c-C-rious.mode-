#ifndef REGISTROS_H_
#define REGISTROS_H_

#include <commons/collections/dictionary.h>
#include <commons/string.h>

typedef enum
{
    PC,
    AX,
    BX,
    CX,
    DX,
    EAX,
    EBX,
    ECX,
    EDX,
    SI,
    DI
} t_cod_registro;

void inicializar_diccionario_registros();
t_cod_registro obtener_cod_registros_desde_string(char *registro_string);

#endif /* REGISTROS_H_ */