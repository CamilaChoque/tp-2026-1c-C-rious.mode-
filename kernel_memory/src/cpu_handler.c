#include "../include/kernel_memory.h"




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
                recibir_solicitud_de_contexto();
                
                break;

            case ACTUALIZAR_CONTEXTO:
                recibir_contexto_actualizado();
                break;

            case OBTENER_INSTRUCCION:
                enviar_instruccion();
                break;

            default:
                log_error(logger, "Operacion desconocida CPU");
                break;
        }

        eliminar_paquete(paquete);
    }
}

void recibir_solicitud_de_contexto(int socket_cpu)
{
    int size;
    void* datos = recibir_buffer(&size, socket_cpu);
    t_buffer buffer;
    buffer.size = size;
    buffer.offset = 0;
    buffer.stream = datos;
    uint32_t pid = leer_uint32_de_buffer(&buffer);
    log_info(logger, "CPU pidió contexto");
    t_pcb_memoria* proceso = buscar_proceso(pid);
    if (proceso == NULL)
    {
        log_error(logger, "PID no encontrado");
        free(datos);
        return;
    }
    t_contexto contexto;
    contexto.pid = proceso->pid;
    contexto.registros = &(proceso->registros);
    enviar_contexto(socket_cpu, &contexto);
        free(datos);
}




void enviar_contexto(int socket_cpu, t_contexto* contexto)
{
    t_buffer* buffer = serializar_contexto(contexto);
    t_paquete* paquete = crear_paquete(ENVIAR_CONTEXTO);
    agregar_a_paquete(paquete, buffer->stream, buffer->size);
    enviar_paquete(paquete, socket_cpu);
    liberar_buffer(buffer);
    eliminar_paquete(paquete);
}