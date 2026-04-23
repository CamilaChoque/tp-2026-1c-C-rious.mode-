#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include "../../utils/include/utils.h"

extern t_log *logger;
extern bool g_interrupciones_pendientes;

void ejecutar_proceso(void *argumento);
void desalojar_proceso(void *argumento);
void fetch();
void decode();
void execute();
void chequear_interrupciones();

#endif /* CICLO_INSTRUCCION_H_ */