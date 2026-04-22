#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include "comunicaciones.h" //en revision, desconozoc si causa recursividad infinita

t_list* cpus_conectadas;

void push_a_ready(pcb_t* proceso);


#endif