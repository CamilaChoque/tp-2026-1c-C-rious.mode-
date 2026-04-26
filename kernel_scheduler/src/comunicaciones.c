#include "../include/comunicaciones.h"

int socket_cpu;
int socket_io;


pthread_mutex_t mtx_cpus;
sem_t sem_hay_cpu_libre;
t_list* cpus_conectadas;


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

            t_cpu_info* cpu = malloc(sizeof(t_cpu_info)); //pregunta: ¿t_cpu_info necesario si ya existe t_cpu?
            
            cpu->socket = socket_cliente;
            cpu->id = id_cpu;
            cpu->proceso_actual = NULL;

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            log_info(logger, "## CPU %d Conectada",id_cpu);

            sem_post(&sem_hay_cpu_libre);

            //ponerlo en una funcion para que sea mas claro: linea 46 al 48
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

            // Aca habria que implementar lo mismo que en CPU para enlistar los IO.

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

//añadir aca ejeuctar_proceso
void *atender_cpu(void *arg)
{   
    int socket = *(int *)arg;
    free(arg);

    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);

    op_code cod_op = recibir_operacion(socket);
    while(cod_op != HANDSHAKE_ERROR)
    {
        switch(cod_op)
        {
            case SYSCALL_IO_SLEEP: 
                t_pcb proceso = recibir_paquete(socket,SYSCALL_IO_SLEEP);
                pasar_a_block(proceso);
                enviar_IO(IO_SLEEP, proceso);break;
            case SYSCALL_IO_STDIN:
                t_pcb proceso = recibir_paquete(socket,SYSCALL_IO_SLEEP);
                pasar_a_block(proceso);
                enviar_IO(IO_STDIN, proceso);break;
            case SYSCALL_IO_STDOUT:
                t_pcb proceso = recibir_paquete(socket,SYSCALL_IO_SLEEP);
                pasar_a_block(proceso);
                enviar_IO(IO_STDOUT, proceso);break;
            case SYSCALL_INIT_PROC: 
                t_pcb proceso_nuevo = recibir_paquete(socket,NUEVO_PROCESO);
                pasar_a_ready(proceso_nuevo);break;
            case SYSCALL_EXIT: 
                t_pcb proceso_terminado = recibir_paquete(socket,SYSCALL_EXIT);
                pasar_a_exit(proceso_terminado);break;
            case FIN_IO:
                t_pcb proceso = recibir_paquete(socket,SYSCALL_IO_SLEEP);
                pasar_a_ready(proceso);break;
            default:
            {
                log_error(logger,"Operacion desconocida desde CPU socket %d", socket);
                break;
            }
        }
        cod_op = recibir_operacion(socket);
        
    }
    log_info(logger,"CPU desconectada, socket %d", socket);
    close(socket);
    return NULL;
}

void *atender_io(void *arg)
{
    int socket = *(int *)arg;
    free(arg);

    log_info(logger, "Se conecto io al kernel en socket %d", socket);

    op_code cod_op = recibir_operacion(socket);
    while (cod_op != HANDSHAKE_ERROR)
    {
        switch (cod_op)
        {
            default:
            {
                log_error(logger, "Operacion desconocida desde IO socket %d", socket);
                break;
            }
        }
        cod_op = recibir_operacion(socket);
    }

    log_info(logger, "IO desconectada, socket %d", socket);
    close(socket);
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

void* recibir_paquete(int socket_cliente,op_code operacion){
    int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create(); //crea una lista para sacarlo de a uno
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
    switch (operacion){
    case NUEVO_PROCESO: 
        break;
    
    default:
        break;
    }
}