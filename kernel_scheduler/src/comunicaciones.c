#include <../include/comunicaciones.h>

int socket_cpu;
int socket_io;



t_list* cpus_conectadas;

pthread_mutex_t mtx_ready;
pthread_mutex_t mtx_lista_procesos;
pthread_mutex_t mtx_cpus;
sem_t sem_hay_cpu_libre;
sem_t sem_hay_proceso_ready;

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
            int id_cpu;

            recv(socket_cliente,&id_cpu,sizeof(int), MSG_WAITALL);

            t_cpu_info* cpu = malloc(sizeof(t_cpu_info));
            cpu->socket = socket_cliente;
            cpu->idid = id_cpu;
            cpu->proceso_actualproceso_actual = NULL;

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            log_info(logger, "## CPU %d Conectada",id_cpu);

            sem_post(&sem_hay_cpu_libre);

            t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            enviar_paquete(respuesta, socket_cliente);
            eliminar_paquete(respuesta);

            int *socket_cpu_hilo = malloc(sizeof(int));
            *socket_cpu_hilo = socket_cliente;
            pthread_t hilo_cpu;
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