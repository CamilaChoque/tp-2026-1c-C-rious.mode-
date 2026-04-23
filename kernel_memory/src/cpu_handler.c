#include "../include/kernel_memory.h"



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

    op_code op = ENVIAR_CONTEXTO;
    send(socket_cpu, &op, sizeof(op_code), 0);

    send(socket_cpu, &(buffer->size), sizeof(uint32_t), 0);
    send(socket_cpu, buffer->stream, buffer->size, 0);

    liberar_buffer(buffer);
}