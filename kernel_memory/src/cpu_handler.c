#include "../include/handlers.h"



void atender_cpu(int socket_cpu)
{
    while (1)
    {
        t_paquete* paquete = llenar_paquete_para_deserializar(socket_cpu);

        if (paquete == NULL)
        {
            log_error(logger, "CPU desconectada");
            close(socket_cpu);
            return;
        }

        switch (paquete->codigo_operacion)
        {
            case OBTENER_CONTEXTO:
                obtener_contexto_handler(socket_cpu, paquete->buffer, lista_de_procesos);
                break;

            case ACTUALIZAR_CONTEXTO:
                recibir_contexto_actualizado();
                break;

            case OBTENER_INSTRUCCION:
                enviar_instruccion_handler(socket_cpu, paquete->buffer, lista_de_procesos);
                break;

            default:
                log_error(logger, "Operacion desconocida CPU");
                break;
        }

        eliminar_paquete(paquete);
    }
}

/*t_pcb_memoria* buscar_proceso(uint32_t pid)
{} //desarrollarla 

void recibir_solicitud_de_contexto(int socket_cpu, t_buffer* buffer)
{
    uint32_t pid = leer_uint32_de_buffer(buffer);
    log_info(logger, "CPU pidió contexto");
    t_pcb_memoria* proceso = buscar_proceso(pid);
    if (proceso == NULL)
    {
        log_error(logger, "PID no encontrado");
        return;
    }
    t_contexto contexto;
    contexto.pid = proceso->pid;
    contexto.registros = &(proceso->registros);
    enviar_contexto(socket_cpu, &contexto);
}
*/

t_contexto* armar_contexto_con_pcb (t_pcb_memoria* pcb){
    t_contexto* auxiliar = malloc (sizeof(t_contexto));
    auxiliar->pid = pcb->pid;
    auxiliar->registros = &(pcb->registros);
    return auxiliar;
}



void enviar_contexto(int socket_cpu, t_contexto* contexto)
{
    t_buffer* buffer = serializar_contexto(contexto);
    op_code op = ENVIAR_CONTEXTO;
    
    t_paquete * paquete = crear_paquete(op);
    paquete -> buffer = buffer;

    enviar_paquete(paquete, socket_cpu);

    eliminar_paquete(paquete);
}
