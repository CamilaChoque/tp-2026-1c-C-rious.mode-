#include <../include/comunicaciones.h>

int socket_cpu;
int socket_io;

void *atender_cliente(void *arg)
{
    int socket_cliente = *(int *)arg;
    free(arg);

    op_code cod_op = recibir_operacion(socket_cliente);

    while (cod_op != HANDSHAKE_ERROR)
    {

        switch (cod_op)
        {

        case CPU:
        {

            log_info(logger, "## CPU <ID> Conectada"); // aca esta harcodeado, deberia poner el ID REAL, luego se arreglara.
            op_code respuesta = HANDSHAKE_OK;
            send(socket_cliente, &respuesta, sizeof(op_code),0);
            

            // t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            // enviar_paquete(respuesta, socket_cliente);
            // eliminar_paquete(respuesta);

            pthread_t hilo_cpu;
            int *socket_cpu_hilo = malloc(sizeof(int));
            *socket_cpu_hilo = socket_cliente;
            pthread_create(&hilo_cpu, NULL, atender_cpu, socket_cpu_hilo);
            pthread_detach(hilo_cpu);

            break;
        }

        case IO:
        {

            log_info(logger, "## IO <ID> Conectada");
            op_code respuesta = HANDSHAKE_OK;
            send(socket_cliente,&respuesta, sizeof(op_code), 0);

            // t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            // enviar_paquete(respuesta, socket_cliente);
            // eliminar_paquete(respuesta);

            pthread_t hilo_io;
            int *socket_io_hilo = malloc(sizeof(int));
            *socket_io_hilo = socket_cliente;
            pthread_create(&hilo_io, NULL, atender_io, socket_io_hilo);
            pthread_detach(hilo_io);

            break;
        }
        default:
        {
            log_error(logger, "Operacion desconocida.");
            break;
        }
        }
        cod_op = recibir_operacion(socket_cliente);
    }
    close(socket_cliente);
    return NULL;
    // Revisar como atender todas los mensajes de los modulos, no sirve en las syscall, porque no llevan el cod_op.
}

void *atender_cpu(void *arg)
{
    int socket = *(int *)arg;

    log_info(logger, "Se conecto cpu al kernel.");
    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);
    free(arg);
    return NULL;
}

void *atender_io(void *arg)
{
    int socket = *(int *)arg;

    log_info(logger, "Se conecto io al kernel.");
    log_info(logger, "Se conecto io al kernel en socket %d", socket);
    free(arg);
    return NULL;
}
//implementar while para mantener la conexion de los atender_modulo.


void aceptar_conexion(int socket_cliente)
{
    pthread_t hilo_cliente;
    int *socket_cliente_hilo = malloc(sizeof(int));
    *socket_cliente_hilo = socket_cliente;
    int result = pthread_create(&hilo_cliente, NULL, atender_cliente, socket_cliente_hilo);
    pthread_detach(hilo_cliente);
    if (result != 0)
    {
        perror("Error creando hilo");
        close(socket_cliente);
        free(socket_cliente_hilo);
    }
}