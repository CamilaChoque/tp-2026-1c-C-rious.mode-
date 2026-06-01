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
    
    pthread_mutex_lock(&mtx_cpus);
    t_cpu *cpu_actual = obtener_elemento(cpus_conectadas, por_cpu, &socket);
    pthread_mutex_unlock(&mtx_cpus);
    
    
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
                cancelar_quantum(socket); //internamente verifica si es necesario o no aplicarlo
                t_cxt_sleep *contexto = recv_contexto_sleep(socket);
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_SLEEP;
                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

                
                if (!list_any_satisfy(l_block, en_io_sleep))
                { // si en la lista de bloqueos hay alguien que tambien esta esperando para uar este recurso entonces hay que respetar la fila - NO SE USA COLAS XQ ACA ESTOY BUSCANDO UN ELEMENTO y en las colas no se hace eso - //si fuera NULL significa que no hay nadie que espera ese recurso
                    // proceso->contexto_io=(t_cxt_sleep*)contexto;
                    enviar_interrupcion(cpu_actual, INTERRUPCION); //xq la cpu no sabe que la syscall interrumpen
                    enviar_IO(IO_SLEEP, contexto);
                }
                
                pasar_a_block(proceso, cpu_actual);
                break;
            }

            case SYSCALL_IO_STDIN:
            {
                cancelar_quantum(socket);
                t_cxt_std *contexto = recv_contexto_std(socket);
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_STDIN;
                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));

                if (!list_any_satisfy(l_block, en_io_stdin))
                { 
                    enviar_interrupcion(cpu_actual, INTERRUPCION); //xq la cpu no sabe que la syscall interrumpen
                    enviar_IO(IO_STDIN, contexto);
                }
                pasar_a_block(proceso, cpu_actual);
                break;
            }

            case SYSCALL_IO_STDOUT:
            {   
                cancelar_quantum(socket);
                t_cxt_std *contexto = recv_contexto_std(socket);
                t_pcb *proceso = cpu_actual->proceso_actual;
                proceso->peticion_externa = IO_STDOUT;
                log_info(logger, "##(%d) - Solicitó syscall: %s", proceso->pid, cod_op_a_string(cod_op));
                if (!list_any_satisfy(l_block, en_io_stdout))
                { 
                    enviar_interrupcion(cpu_actual, INTERRUPCION); //xq la cpu no sabe que la syscall interrumpen
                    enviar_KM(SYSCALL_IO_STDOUT,contexto,socket);
                }
                pasar_a_block(proceso, cpu_actual);
                break;
            }
            case SYSCALL_INIT_PROC: //iniciar proceso pero no significa que el proceso actual termine
            {
                t_cxt_init *contexto = recv_contexto_init(socket);

                crear_proceso(contexto->pid, contexto->prioridad, contexto->path_intrucciones);
                break;
            }
            case SYSCALL_EXIT:
            {
                cancelar_quantum(socket);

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

                if (proceso != NULL)
                {
                    log_info(logger, "## (%d) Desalojado por fin de quamtum, vuelve a READY", proceso->pid);
                    pasar_a_ready(proceso);   
                }else{
                    log_warning(logger, "No se encontro el PID %d en l_exec durante el desalojo", proceso->pid);
                }

                if(cpu_actual!=NULL){
                    pthread_mutex_lock(&mtx_cpus);
                    cpu->estado = LIBRE;
                    cpu->proceso_actual = NULL;
                    pthread_mutex_unlock(&mtx_cpus);
                    sem_post(&sem_hay_cpu_libre);
                }
                break;
            }
            default:
            {
                log_error(logger, "Operacion desconocida desde CPU socket %d", socket);
                break;
            }
        }
        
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
    uint32_t pid = recv_pid(socket);
    pthread_mutex_lock(&mtx_block);
    t_pcb* proceso = obtener_elemento(l_block,por_pid,pid);
    pthread_mutex_unlock(&mtx_block);
    
    if (proceso == NULL){
        log_warning(logger,"## (%d) No existe. No pasa a READY",proceso->pid);
        return;
    }
    while (1)
    {
        switch (cod_op)
        {
            case FIN_IO_STDIN:
            {
                char* caracteres_leidos = recv_string(socket);
                log_info(logger,"## (%d) Finalizó IO, no pasa a READY falta guardarlos en memoria",proceso->pid);
                enviar_KM(SYSCALL_STDIN,caracteres_leidos,socket); //no paso a ready hasta que km me confirme
                break;
            }
            case FIN_IO_SLEEP:
            case FIN_IO_STDOUT:{
                pthread_mutex_lock(&mtx_block);
                t_pcb* proceso = extraer_elemento(l_block,por_pid,pid);
                pthread_mutex_unlock(&mtx_block);
                log_info(logger,"## (%d) Finalizó IO, pasa a READY",proceso->pid);
                pasar_a_ready(proceso);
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

        case RESPUESTA_LECTURA_MEMORIA: //STDIN
        {
            uint32_t pid = recv_pid(socket);
            t_pcb* proceso = extraer_elemento(l_block,por_pid,pid);
            if (proceso != NULL)
                {
                    log_info(logger,"## (%d) pasa a READY, caracteres guardados",proceso->pid);
                    pasar_a_ready(proceso);
                    
                }else{
                    log_warning(logger,"## (%d) Finalizó IO-STDIN, pero no existe. No pasa a READY",proceso->pid);
                }
            break;
        }

        case RESPUESTA_ESCRITURA_MEMORIA: //del STDOUT
        {
            char* bytes_obtenidos = recv_string(socket);
            enviar_IO(IO_STDOUT, bytes_obtenidos,socket);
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

    void *stream_std = obtener_buffer(socket_cliente); // bytes del sockets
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

uint32_t recv_pid(int socket)
{
    t_buffer* buffer = obtener_buffer(socket); // bytes del sockets: me tiene que pasar texto y longitud
    u_int32_t pid;
    leer_buffer(buffer, &(pid), sizeof(u_int32_t));

    liberar_buffer(buffer);
    return pid;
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

char* recv_string(int socket){ //generico para reutilizarlo
    t_buffer* buffer = obtener_buffer(socket); // bytes del sockets: me tiene que pasar texto y longitud
    u_int32_t longitud;
    leer_buffer(buffer, &(longitud), sizeof(u_int32_t));

    char* caracteres_leidos = malloc(longitud+1);

    leer_buffer(buffer,caracteres_leidos,longitud);
    liberar_buffer(buffer);
    return caracteres_leidos;
}
/*ENVIOS*/
void enviar_KM(op_code operacion, void*arg, int socket_fd)
{
    t_paquete *paquete = NULL;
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
            uint32_t tamanio_buffer = sizeof(uint32_t)+longitud;

            t_paquete *paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(tamanio_buffer);
            agregar_string_a_buffer(paquete->buffer,longitud,pedido);
            break;
        }

        case SYSCALL_STDOUT:{
            t_cxt_std* pedido = (t_cxt_std*)arg;
            uint32_t tamanio_buffer = (sizeof(uint32_t)*2)+sizeof(int); //pid+direc_logica+tamanio
            t_paquete *paquete = crear_paquete(operacion);
            paquete->buffer = crear_buffer(tamanio_buffer);
            agregar_uint32_a_buffer(paquete->buffer,pedido->tamanio);
            agregar_uint32_a_buffer(paquete->buffer,pedido->pid);
            agregar_uint32_a_buffer(paquete->buffer,pedido->direc_logica);

        }
        default:
            break;
        }

        if (paquete != NULL) {
            enviar_paquete(paquete, socket_fd);
            eliminar_paquete(paquete);
        }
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
            char* bytes_obtenidos = (char *)arg;
            uint32_t tamanio = strlen(bytes_obtenidos)+1;

            uint32_t tamanio_buffer = sizeof(uint32_t)+tamanio;
            paquete->buffer = crear_buffer(tamanio_buffer);

            agregar_string_a_buffer(paquete->buffer,tamanio,bytes_obtenidos);
            break;
        case IO_STDIN:
            paquete->buffer = crear_buffer(sizeof(uint32_t)* 3);
            cargar_paquete_stdin(paquete, arg);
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
void cargar_paquete_stdin(t_paquete *paquete, void *arg)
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
