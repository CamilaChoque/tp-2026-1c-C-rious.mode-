#include "../include/conectividad.h"
#include "../include/serializacion.h"
#include "../include/estructuras.h"
#include "../include/kernel_memory_handler.h"
#include "../include/cpu_handler.h"
#include "../include/io_handler.h"
#include "../include/evaluaciones.h"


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
            memset(cpu, 0, sizeof(t_cpu));
            cpu->socket = socket_cliente;
            cpu->id = (int)id_cpu;
            cpu->proceso_actual = NULL;
            cpu->estado = LIBRE;
            cpu->causante_compactacion=false;
            cpu->desalojado=false;
            pthread_mutex_init(&cpu->mtx_cpu, NULL);

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            sem_post(&sem_hay_cpus_libre);

            log_info(logger, "## CPU %d Conectada", id_cpu);
            

            int *socket_cpu_hilo = malloc(sizeof(int));
            *socket_cpu_hilo = socket_cliente;
            //pthread_t hilo_cpu;
            pthread_create(&(cpu->hilo_propio), NULL, atender_cpu, socket_cpu_hilo);
            //pthread_detach(hilo_cpu);
            
            op_code saludo = HANDSHAKE_OK;
            send(socket_cliente,&saludo,sizeof(op_code),0);   
            
            return NULL;
        }

        case IO:
        {
            t_buffer *buffer_recibido = obtener_buffer(socket_cliente);
            op_code tipo_io = *(op_code*)buffer_recibido->stream;
            liberar_buffer(buffer_recibido);

            t_io *io = malloc(sizeof(t_io));
            io->socket_fd = socket_cliente;
            io->tipo = tipo_io;
            io->estado = LIBRE;
            io->proceso_actual=NULL;

            pthread_mutex_lock(&mtx_ios);
            list_add(ios_conectadas, io);
            pthread_mutex_unlock(&mtx_ios);

            log_info(logger, "## IO %s Conectada", cod_op_a_string(tipo_io));

            //pthread_t hilo_io;
            pthread_create(&(io->hilo_propio), NULL, atender_io, io);
            //pthread_detach(hilo_io);

            op_code saludo = HANDSHAKE_OK;
            send(socket_cliente,&saludo,sizeof(op_code),0);   

            return NULL;
        }
        default:
        {
            log_error(logger, "Operacion desconocida. La operacion obtenida es: %d, con el op_code: %d.", socket_cliente, cod_op);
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

void cerrar_socket_cpu(void* arg){
    t_cpu* cpu = (t_cpu*) arg;
    if(cpu == NULL) return;

    pthread_mutex_lock(&cpu->mtx_cpu);
    cpu->proceso_actual = NULL;

    if (cpu->socket != -1) {
        // para no quedar bloqueados con el recv() del hilo atender_cpu
        close(cpu->socket); 
        cpu->socket = -1; //lo invalidamos
    }
    pthread_mutex_unlock(&cpu->mtx_cpu);
}

void cerrar_socket_io(void* arg){
    t_io* io = (t_io*) arg;
    if (io != NULL && io->socket_fd != -1) {
        close(io->socket_fd); 
        io->socket_fd = -1;
    }
}

void join_hilos_ios() {
    pthread_mutex_lock(&mtx_ios);
    if (ios_conectadas != NULL) {
        list_iterate(ios_conectadas, cancelar_hilo_io);
    }
    pthread_mutex_unlock(&mtx_ios);
}

void join_hilos_cpus(){
    pthread_mutex_lock(&mtx_cpus);
    if (cpus_conectadas != NULL) {
        list_iterate(cpus_conectadas, cancelar_hilo_cpu);
    }
    pthread_mutex_unlock(&mtx_cpus);
}


