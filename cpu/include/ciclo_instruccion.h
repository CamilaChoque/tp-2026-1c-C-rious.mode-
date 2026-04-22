#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include "../../utils/include/utils.h"

extern t_log *logger;

void ejecutar_proceso(void *argumento);
void desalojar_proceso(void *argumento);

#endif /* CICLO_INSTRUCCION_H_ */