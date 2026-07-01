#include "../include/conectividad.h"
#include "../include/serializacion.h"
#include "../include/estructuras.h"
#include "../include/kernel_memory_handler.h"
#include "../include/cpu_handler.h"
#include "../include/io_handler.h"


int socket_cpu;
int socket_io;
uint32_t pid_a_buscar;
int socket_a_buscar;

void *atender_cliente(void *arg)
{
    int socket_cliente = *(int *)arg;
    free(arg);
    
    op_code cod_op = recibir_operacion(socket_cliente);
    
    if(cod_op==HANDSHAKE_ERROR || cod_op==-1){
        close(socket_cliente);
        return NULL;
    }
    switch (cod_op)
    {
        case CPU:
        {
            
            t_buffer *buffer_recibido = obtener_buffer(socket_cliente);
            uint32_t id_cpu = *(uint32_t*)(buffer_recibido->stream);
            liberar_buffer(buffer_recibido);

            t_cpu *cpu = malloc(sizeof(t_cpu));
            cpu->socket = socket_cliente;
            cpu->id = (int)id_cpu;
            cpu->proceso_actual = NULL;

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            sem_post(&sem_hay_cpu_libre);

            log_info(logger, "## CPU %d Conectada", id_cpu);
            op_code saludo = HANDSHAKE_OK;
            // ponerlo en una funcion para que sea mas claro: linea 46 al 48
            send(socket_cliente,&saludo,sizeof(op_code),0);           
            // t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            // respuesta->buffer = crear_buffer(0); // Corroborar si no deberia ser un send, o si existe un enviar_operacion
            // enviar_paquete(respuesta, socket_cliente);
            // eliminar_paquete(respuesta);

            int *socket_cpu_hilo = malloc(sizeof(int));
            *socket_cpu_hilo = socket_cliente;
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_cpu, socket_cpu_hilo);
            pthread_detach(hilo_cpu);
            
            return NULL;
        }

        case IO:
        {
            t_buffer *buffer_recibido = obtener_buffer(socket_cliente);
            int id_io = *(int *)(buffer_recibido->stream);
            liberar_buffer(buffer_recibido);

            t_io *io = malloc(sizeof(t_io));
            io->socket_fd = socket_cliente;
            io->io_id = id_io;
            io->estado = LIBRE;
            io->proceso_actual=NULL;

            pthread_mutex_lock(&mtx_ios);
            list_add(ios_conectadas, io);
            pthread_mutex_unlock(&mtx_ios);

            log_info(logger, "## IO %d Conectada", id_io);

            op_code saludo = HANDSHAKE_OK;
            // ponerlo en una funcion para que sea mas claro: linea 46 al 48
            send(socket_cliente,&saludo,sizeof(op_code),0);         
            // t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            // respuesta->buffer = crear_buffer(0);
            // enviar_paquete(respuesta, socket_cliente);
            // eliminar_paquete(respuesta);

            // t_io *io_hilo = malloc(sizeof(t_io));
            // *io_hilo = *io;
            pthread_t hilo_io;
            pthread_create(&hilo_io, NULL, atender_io, io);
            pthread_detach(hilo_io);
            return NULL;
        }
        default:
        {
            log_error(logger, "Operacion desconocida.");
            close(socket_cliente);
            return NULL;
        }
    }
}


void aceptar_conexion(int socket_cliente)
{
    pthread_t hilo_cliente;
    int *socket_cliente_hilo = malloc(sizeof(int));
    *socket_cliente_hilo = socket_cliente;
    int result = pthread_create(&hilo_cliente, NULL, atender_cliente, socket_cliente_hilo);
    
    if (result != 0)
    {
        perror("Error creando hilo");
        close(socket_cliente);
        free(socket_cliente_hilo);
    }else{
        pthread_detach(hilo_cliente);
    }
}








