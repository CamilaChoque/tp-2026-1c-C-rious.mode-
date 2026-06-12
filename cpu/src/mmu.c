#include "../include/mmu.h"

int mmu_traducir(uint32_t direccion_logica)
{
    int num_segmento = (uint32_t)floor(direccion_logica / g_tam_max_segmento);
    int desplazamiento = direccion_logica % g_tam_max_segmento;

    uint32_t direccion_fisica = obtener_direccion_fisica(num_segmento, desplazamiento);

    return direccion_fisica;
}

int obtener_direccion_fisica(int num_segmento, int desplazamiento)
{
    bool _segmento_id(void *ptr)
    {
        t_segmento *segmento = (t_segmento *)ptr;
        return (segmento->id == num_segmento);
    }

    t_segmento *seg = list_find(g_contexto->tabla_segmentos->segmentos, (void *)_segmento_id);

    uint32_t base = seg->base;

    return (int)base + desplazamiento;
}