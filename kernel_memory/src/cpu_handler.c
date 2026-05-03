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

/**
 * @brief funcion encargada de responder a obtener_contexto
 * 
 * @param socket_cliente socket del kernel scheduler
 * @param buffer de datos que recibio
 * @param lista_de_procesos global
 */
void obtener_contexto_handler (int socket_cliente, t_buffer *buffer, t_list* lista_de_procesos){
    uint32_t pid = leer_uint32_de_buffer(buffer); 
    t_pcb_memoria* auxiliar = buscar_en_lista_por_pid (lista_de_procesos, pid);
    if(auxiliar != NULL){
    t_contexto* contexto = armar_contexto_con_pcb(auxiliar);
    enviar_contexto(socket_cliente, contexto);
    free(contexto);
    }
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
