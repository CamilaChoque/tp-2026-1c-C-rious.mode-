#ifndef MMU_H_
#define MMU_H_

#include <math.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"

extern uint32_t g_tam_max_segmento;
extern t_contexto *g_contexto;

int mmu_traducir(uint32_t direccion_logica);
int obtener_direccion_fisica(int num_segmento, int desplazamiento);

#endif /* MMU_H_ */
