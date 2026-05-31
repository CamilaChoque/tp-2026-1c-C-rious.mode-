#include "../include/comunicaciones.h"
#include "../include/planificacion.h"
#include "../include/serializacion.h"

int socket_cpu;
int socket_io;
int pid_a_buscar;
int socket_a_buscar;

void *atender_cliente(void *arg)
{
    int socket_cliente = *(int *)arg;
    free(arg);

    op_code cod_op = recibir_operacion(socket_cliente);

    while (1)
    {

        switch (cod_op)
        {

        case CPU:
        {
            int tamanio_buffer;
            void* stream_recibido = obtener_buffer(&tamanio_buffer,socket_cliente);

            uint32_t id_cpu = *(uint32_t*)stream_recibido;
            free(stream_recibido);

            t_cpu *cpu = malloc(sizeof(t_cpu));
            cpu->socket = socket_cliente;
            cpu->id = (int)id_cpu;
            cpu->proceso_actual = NULL;

            pthread_mutex_lock(&mtx_cpus);
            list_add(cpus_conectadas, cpu);
            pthread_mutex_unlock(&mtx_cpus);

            sem_post(&sem_hay_cpu_libre);
            
            log_info(logger, "## CPU %d Conectada", id_cpu);

            // ponerlo en una funcion para que sea mas claro: linea 46 al 48
            t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            respuesta->buffer = crear_buffer(0); 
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
            int tamanio_buffer;
            void* stream_recibido = obtener_buffer(&tamanio_buffer,socket_cliente);

            int id_io = *(int*)stream_recibido;
            free(stream_recibido);

            t_io *io = malloc(sizeof(t_io));
            io->socket_fd = socket_cliente;
            io->io_id = id_io;
            io->estado = LIBRE;

            pthread_mutex_lock(&mtx_ios);
            list_add(ios_conectadas, io);
            pthread_mutex_unlock(&mtx_ios);

            log_info(logger, "## IO %d Conectada", id_io);

            t_paquete *respuesta = crear_paquete(HANDSHAKE_OK);
            respuesta->buffer = crear_buffer(0);
            enviar_paquete(respuesta, socket_cliente);
            eliminar_paquete(respuesta);

            t_io *io_hilo = malloc(sizeof(t_io));
            *io_hilo = *io;
            pthread_t hilo_io;
            pthread_create(&hilo_io, NULL, atender_io, io_hilo);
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
    free(arg);

    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);

    t_cpu *cpu_actual = obtener_cpu(cpus_conectadas, por_cpu, &socket)
    
    while (1)
    {
        op_code cod_op = recibir_operacion(socket);
        
        switch (cod_op)
        {

        case SYSCALL_MUTEX_CREATE:
        {
            
            uint32_t tamanio_nombre;
            char *nombre_recibido = (char *)obtener_buffer(&tamanio_nombre, socket);
            t_pcb *proceso = cpu_actual->proceso_actual;
            
            mutex_create(nombre_recibido,proceso);
            /*log_info(logger, "## (%d) Solicita syscall: MUTEX_CREATE %s", proceso->pid, nombre_recibido);

            t_mutex *nuevo_mutex = malloc(sizeof(t_mutex));
            nuevo_mutex->nombre = malloc(strlen(nombre_recibido) + 1);
            strcpy(nuevo_mutex->nombre, nombre_recibido);

            nuevo_mutex->valor = 1;
            nuevo_mutex->proceso_asignado= NULL;
            nuevo_mutex->bloqueados = list_create();

            pthread_mutex_lock(&mtx_mutex);
            list_add(lista_global_mutex, nuevo_mutex);
            pthread_mutex_unlock(&mtx_mutex);*/

            free(nombre_recibido);
            break;
        }

        // case SYSCALL_MUTEX_CREATE: llama logica-crear-mutex que estara en admin_mutex break;
        case SYSCALL_MUTEX_UNLOCK:
        {
            t_mutex *contexto = recv_contexto_mutex(socket);
            mutex_unlock(contexto);
            break;
        }
        case SYSCALL_MUTEX_LOCK:
        {
            t_mutex *contexto = recv_contexto_mutex(socket);
            mutex_lock(contexto, cpu_actual);
            break;
        }
        case SYSCALL_MEM_ALLOC:
        {
            t_cxt_memoria *contexto = recv_contexto_memoria(socket);
            enviar_KM(MEM_ALLOC, contexto, socket);
            break;
        }

        case SYSCALL_MEM_FREE:
        {
            t_cxt_memoria *contexto = recv_contexto_memoria(socket);
            enviar_KM(MEM_FREE, contexto, socket);
            break;
        }

        case SYSCALL_IO_SLEEP:
        {
            t_cxt_sleep *contexto = recv_contexto_sleep(socket);
            t_pcb *proceso = cpu_actual->proceso_actual;
            proceso->peticion_externa = IO_SLEEP;
            log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

            
            if (list_any_satisfy(l_block, en_io_sleep))
            { // si en la lista de bloqueos hay alguien que tambien esta esperando para uar este recurso entonces hay que respetar la fila - NO SE USA COLAS XQ ACA ESTOY BUSCANDO UN ELEMENTO y en las colas no se hace eso - //si fuera NULL significa que no hay nadie que espera ese recurso
                // proceso->contexto_io=(t_cxt_sleep*)contexto;
                pasar_a_block(proceso, cpu_actual);
            }
            else
            {
                enviar_interrupcion(cpu_actual, INTERRUPCION); //xq la cpu no sabe que la syscall interrumpen
                enviar_IO(IO_SLEEP, contexto);
            }
            break;
        }

        case SYSCALL_IO_STDIN:
        {
            
            t_cxt_std *contexto = recv_contexto_std(socket);
            t_pcb *proceso = cpu_actual->proceso_actual;
            proceso->peticion_externa = IO_STDIN;
            log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

            if (list_any_satisfy(l_block, en_io_stdin))
            { 
                pasar_a_block(proceso, cpu_actual);
            }
            else
            {
                t_paquete *paquete = crear_paquete(IO_STDIN);
                paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);

                agregar_uint32_a_buffer(paquete->buffer, contexto->pid);
                agregar_uint32_a_buffer(paquete->buffer, contexto->tamanio);
                agregar_uint32_a_buffer(paquete->buffer, contexto->direc_logica);

                t_io *io_disponible = list_find(ios_conectadas, esta_disponible_io);
                if (io_disponible != NULL)
                {
                    enviar_paquete(paquete, io_disponible->socket_fd);
                }
                eliminar_paquete(paquete);
            }
            break;
        }

        case SYSCALL_IO_STDOUT:
        {   
            t_cxt_std *contexto = recv_contexto_std(socket);
            t_pcb *proceso = cpu_actual->proceso_actual;
            proceso->peticion_externa = IO_STDOUT;
            log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

            cancelar_quantum(socket);
            pasar_a_block(proceso, cpu_actual);

            t_paquete *paquete = crear_paquete(PETICION_LECTURA_MEMORIA);
            paquete->buffer = crear_buffer(sizeof(uint32_t)* 3);

            agregar_uint32_a_buffer(paquete->buffer, contexto->pid);
            agregar_uint32_a_buffer(paquete->buffer, contexto->tamanio);
            agregar_uint32_a_buffer(paquete->buffer, contexto->direc_logica);

            enviar_paquete(paquete, socket_kernel_memory);
            eliminar_paquete(paquete);

            break;
        }
        case SYSCALL_INIT_PROC:
        {
            t_cxt_init *contexto = recv_contexto_init(socket);

            crear_proceso(contexto->pid, contexto->prioridad, contexto->path_intrucciones);
            break;
        }
        case SYSCALL_EXIT:
        {
            int pid_buscado = recv_pid(socket);

            pthread_mutex_lock(&mtx_exec);
            t_pcb *proceso = extraer_elemento(l_exec, por_pid, &pid_buscado);
            pthread_mutex_unlock(&mtx_exec);

            if (proceso != NULL)
            {
                pasar_a_exit(proceso, cpu_actual, "SUCCESS");
            }
            else
            {
                log_warning(logger, "No se encontro el PID %d en l_exec", pid_buscado);
            }
            break;
        }

        case PROCESO_DESALOJADO:
        {
            int pid_buscado = recv_pid(socket);

            pthread_mutex_lock(&mtx_exec);
            t_pcb *proceso = extraer_elemento(l_exec, por_pid, &pid_buscado);
            pthread_mutex_unlock(&mtx_exec);

            if (proceso != NULL && cpu_actual != NULL)
            {
                log_info(logger, "## (%d) Desalojado por fin de quamtum, vuelve a READY", proceso->pid);
                pasar_a_ready(proceso);   
            }
            break;
        }
        default:
        {
            log_error(logger, "Operacion desconocida desde CPU socket %d", socket);
            break;
        }
        }
        if(cod_op != PROCESO_DESALOJADO && strcmp(algoritmo, "RR") == 0){
            cancelar_quantum(socket);
        }
        cpu_actual->estado = LIBRE;
        cpu->proceso_actual = NULL;
        sem_post(&sem_hay_cpu_libre);
    }
    log_info(logger, "CPU desconectada, socket %d", socket);
    close(socket);
    return NULL;
}

void *atender_io(void *arg)
{
    t_io *io = (t_io *)arg;
    int socket = io->socket_fd;
    free(arg);

    log_info(logger, "Se conecto io al kernel en socket %d", socket);

    op_code cod_op = recibir_operacion(socket);
    while (1)
    {
        switch (cod_op)
        {
            case FIN_IO_SLEEP:
            case FIN_IO_STDOUT:
            case FIN_IO_STDIN:
            {
                char* caracteres_leidos = recv_string(socket);
                
                //-----------------------
                int tamanio_buffer;
                void* stream = obtener_buffer(&tamanio_buffer, socket);

                int pid_buscado = *(int*)stream;
                free(stream);

                pthread_mutex_lock(&mtx_block);
                t_pcb *proceso = extraer_elemento(l_block, por_pid, &pid_buscado);
                pthread_mutex_unlock(&mtx_block);

                if (proceso != NULL)
                {

                    atender_siguiente_en_espera(proceso->peticion_externa); // atiende la prox peticion que el ultimo proceso soltó
                    log_info(logger, "##(%d) finalizo IO, pasa a READY", proceso->pid);

                    if (proceso->contexto_io != NULL)
                    {
                        free(proceso->contexto_io);
                        proceso->contexto_io = NULL;
                    }
                    pasar_a_ready(proceso); // Verificar si lo hace en otra instancia 
                }
                else
                {
                    log_warning(logger, "El IO terminó con el PID %d pero no estaba en l_block!", pid_buscado);
                }
                break;
            }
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

void *atender_memoria(void *arg)
{
    int socket = *(int *)arg;
    free(arg);

    op_code cod_op = recibir_operacion(socket);

    while (1)
    {

        switch (cod_op)
        {

        case RESPUESTA_LECTURA_MEMORIA:
        {

            int tamanio_buffer;

            void *stream = obtener_buffer(&tamanio_buffer, socket);

            int offset = 0;

            int pid = *(int*)(stream + offset);
            offset += sizeof(int);

            int tamanio = *(int*)(stream + offset);
            offset += sizeof(int);

            void* string = stream + offset;

            t_paquete *paquete = crear_paquete(IO_STDOUT);

            paquete->buffer = crear_buffer((sizeof(uint32_t) * 3) + tamanio);
            agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pid);
            agregar_string_a_buffer(paquete->buffer, (uint32_t)tamanio, (char *)string);

            t_io *io_disponible = list_find(ios_conectadas, esta_disponible_io);

            if (io_disponible != NULL)
            {
                enviar_paquete(paquete, io_disponible->socket_fd);
            }
            else
            {
                log_warning(logger, "No hay IO disponible para enviar el STDOUT");
            }
            eliminar_paquete(paquete);
            free(stream);
            break;
        }

        case RESPUESTA_ESCRITURA_MEMORIA:
        {
            int tamanio_buffer;
            void* stream = recibir_buffer(&tamanio_buffer, socket);

            int pid = *(int*)stream;
            free(stream);

            pthread_mutex_lock(&mtx_block);
            t_pcb *proceso = extraer_elemento(l_block, por_pid, &pid);
            pthread_mutex_unlock(&mtx_block);

            if (proceso != NULL)
            {
                log_info(logger,"## (%d) Finaliza guardado en memoria de STDIN, pasa a READY",proceso->pid);
                pasar_a_ready(proceso);
            }
            break;
        }

        default:
            log_warning(logger, "Kernel Memory ha enviado algo erroneo.");
            break;
        }
        cod_op = recibir_operacion(socket);
    }
    return NULL;
}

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

/*RECEPCIONES*/
t_mutex *recv_contexto_mutex(int socket_cliente)
{
    t_mutex *solicitud = malloc(sizeof(t_mutex));

    solicitud->bloqueados = list_create();
    solicitud->proceso_asignado = NULL;
    solicitud->valor = false;

    uint32_t size;
    void *stream_std = obtener_buffer(&size, socket_cliente); // bytes del sockets
    //void *buffer = stream_std;
    t_buffer buffer;
    buffer.stream=stream_std;
    buffer.offset=0;

    uint32_t len_nombre;
    leer_buffer(&buffer, &len_nombre, sizeof(uint32_t));

    solicitud->nombre = malloc(len_nombre);
    leer_buffer(&buffer, solicitud->nombre, len_nombre);

    liberar_buffer(buffer);
    free(stream_std);

    return solicitud;
}
t_cxt_std *recv_contexto_std(int socket_cliente)
{
    t_cxt_std *solicitud = malloc(sizeof(t_cxt_std));
    uint32_t size;
    void *stream_std = obtener_buffer((int *)&size, socket_cliente); // bytes del sockets

    // creamos buffer para usar el leer_buffer
    t_buffer *buffer = crear_buffer(size);
    free(buffer->stream);
    buffer->stream = stream_std;

    leer_buffer(buffer, &(solicitud->direc_logica), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->tamanio), sizeof(int));
    leer_buffer(buffer, &(solicitud->pid), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}
t_cxt_sleep *recv_contexto_sleep(int socket_cliente)
{
    t_cxt_sleep *solicitud = malloc(sizeof(t_cxt_sleep));
    uint32_t size;
    void *stream_std = obtener_buffer((int *)&size, socket_cliente); // bytes del sockets

    // creamos buffer para usar el leer_buffer
    t_buffer *buffer = crear_buffer(size);
    free(buffer->stream);
    buffer->stream = stream_std;

    leer_buffer(buffer, &(solicitud->tiempo), sizeof(int));
    leer_buffer(buffer, &(solicitud->pid), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}

int recv_pid(int socket_cliente)
{
    uint32_t size = recibir_uint32(socket_cliente);
    t_buffer *buffer = crear_buffer(size);

    recv(socket_cliente, buffer->stream, size, MSG_WAITALL);

    int pid_recv = leer_uint32_de_buffer(buffer); // tiempo o pid

    liberar_buffer(buffer);
    return pid_recv;
}

t_cxt_memoria *recv_contexto_memoria(int socket_cliente)
{
    t_cxt_memoria *solicitud = malloc(sizeof(t_cxt_memoria));
    uint32_t size;
    void *stream_memo = obtener_buffer((int *)&size, socket_cliente); // bytes del sockets

    // creamos buffer para usar el leer_buffer
    t_buffer *buffer = crear_buffer(size);
    free(buffer->stream);
    buffer->stream = stream_memo;

    leer_buffer(buffer, &(solicitud->id_segmento), sizeof(int));
    leer_buffer(buffer, &(solicitud->tamanio), sizeof(int));
    leer_buffer(buffer, &(solicitud->pid), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}

t_cxt_init *recv_contexto_init(int socket_cliente)
{
    t_cxt_init *solicitud = malloc(sizeof(t_cxt_init));
    uint32_t size;
    void *stream_init = obtener_buffer((int *)&size, socket_cliente); // bytes del sockets

    // creamos buffer para usar el leer_buffer
    t_buffer *buffer = crear_buffer(size);
    free(buffer->stream);
    buffer->stream = stream_init;

    leer_buffer(buffer, &(solicitud->path_intrucciones), sizeof(uint32_t));
    leer_buffer(buffer, &(solicitud->prioridad), sizeof(int));
    leer_buffer(buffer, &(solicitud->pid), sizeof(int));
    liberar_buffer(buffer);
    return solicitud;
}

char* recv_string(int socket_cliente){ //generico para reutilizarlo
    t_buffer* buffer = obtener_buffer(socket); // bytes del sockets: me tiene que pasar texto y longitud
    u_int32_t longitud,
    leer_buffer(buffer, &(longitud), sizeof(u_int32_t));

    char* caracteres_leidos = malloc(longitud+1);

    leer_buffer(buffer,caracteres_leidos,longitud);
    liberar_buffer(buffer);
    return caracteres_leidos;
}
/*ENVIOS*/
void enviar_KM(op_code operacion, void*arg, int socket_fd)
{

    switch (operacion)
    {
    case MEM_ALLOC:
    
    case MEM_FREE:{
        t_cxt_memoria* pedido = (t_cxt_memoria*) arg;
        t_paquete *paquete = crear_paquete(operacion);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->id_segmento);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->pid);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->tamanio);
        break;
    }
        
    case SYSCALL_STDIN:{
        char* pedido = (char*) arg;
        uint32_t longitud = strlen(pedido);
        t_paquete *paquete = crear_paquete(operacion);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 3);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->id_segmento);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->pid);
        agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pedido->tamanio);
        break;
    }

    default:
        break;
    }

    enviar_paquete(paquete, socket_fd);
    eliminar_paquete(paquete);
}
void enviar_IO(op_code operacion, void *arg, int socket)
{

    t_io *io_disponible = list_find(ios_conectadas, esta_disponible_io);
    if (io_disponible != NULL)
    {
        t_paquete *paquete = crear_paquete(operacion);
        
        switch (operacion)
        {
        case IO_SLEEP:
            paquete->buffer = crear_buffer(sizeof(uint32_t)* 2);
            cargar_paquete_sleep(paquete, arg);
            break;
        case IO_STDOUT:
            paquete->buffer = crear_buffer(sizeof(uint32_t)* 3);
            cargar_paquete_std(paquete, arg);
            break;
        case IO_STDIN:
            paquete->buffer = crear_buffer(sizeof(uint32_t)* 3);
            cargar_paquete_std(paquete, arg);
            break;
        default:
            log_warning(logger, "Operación invalida");
            eliminar_paquete(paquete);
            return;
        }
        enviar_paquete(paquete, io_disponible->socket_fd;
        eliminar_paquete(paquete);
    }
    else
    {
        log_info(logger, "no hay IO's disponibles para enviar mensaje");
        return;
    }
}

void enviar_interrupcion(t_cpu *cpu, op_code operacion)
{
    t_paquete *paquete = crear_paquete(operacion); // se lo manda para que deje de trabajar la CPU
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)cpu->proceso_actual->pid);

    enviar_paquete(paquete, cpu->socket);
    eliminar_paquete(paquete);
}

void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso)
{
    t_paquete *paquete = crear_paquete(EJECUTAR_PROCESO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    uint32_t pid_enviar = (uint32_t)proceso->pid;

    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)pid_enviar);
    enviar_paquete(paquete, cpu_disponible->socket);
    eliminar_paquete(paquete);
}

void cargar_paquete_sleep(t_paquete *paquete, void *arg)
{
    t_cxt_sleep *contexto = (t_cxt_sleep *)arg;
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->pid);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->tiempo);
}
void cargar_paquete_std(t_paquete *paquete, void *arg)
{
    t_cxt_std *contexto = (t_cxt_std *)arg;
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->pid);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->direc_logica);
    agregar_uint32_a_buffer(paquete->buffer, (uint32_t)contexto->tamanio);
}

void atender_siguiente_en_espera(op_code operacion)
{

    // buscamos al 1er proceso que este esperando esa peticion
    pthread_mutex_lock(&mtx_block);
    t_pcb *proceso = extraer_elemento(l_block, por_operacion, &operacion);
    pthread_mutex_unlock(&mtx_block);

    enviar_IO(operacion, proceso->contexto_io);
}
