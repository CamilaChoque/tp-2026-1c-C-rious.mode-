#include "../include/kernel_memory.h"

/*funcion CrearProceso recibir un PID, un PATH y el directorio, va a crear un pcb_memory 
auxiliar, le va a inicializar en cero los registros, le asigna el PID y al 
auxiliar.instruccion = ObtenerInstrucciones. Retorna auxiliar*/


t_pcb_memoria* crear_proceso(uint32_t pid, char* path, char* directorio)
{
     t_pcb_memoria* auxiliar = malloc(sizeof(t_pcb_memoria));
     auxiliar->pid = pid;
     memset(&(auxiliar->registros), 0, sizeof(t_registros));
      auxiliar->instrucciones = obtener_instrucciones(directorio, path);
      proceso->tabla_segmentos = NULL;
      return auxiliar;}



