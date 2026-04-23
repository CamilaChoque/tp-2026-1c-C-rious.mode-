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
     auxiliar->tabla_segmentos = NULL;
     return auxiliar;}

      /*send al kernel scheduler que esta listo lo del PID 0*/

void enviar_proceso_listo(uint32_t pid)
{
    t_paquete* paquete = crear_paquete(PROCESO_LISTO);
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_scheduler);
       eliminar_paquete(paquete);
}


 



