#include "../include/io_handler.h"
#include "../include/comunicaciones.h"
#include "../include/planificacion.h"
#include "../include/evaluaciones.h"
void *atender_io(void *arg)
{
    t_io *io = (t_io *)arg;
    int socket = io->socket_fd;

    log_debug(logger, "Se conecto io %d al kernel en socket %d",io->tipo, socket); // Esto es necesario aun?
    pthread_mutex_lock(&mtx_ios);
    t_io *io_actual = (t_io*)obtener_elemento(ios_conectadas, por_io, &socket);
    pthread_mutex_unlock(&mtx_ios);

    while (1)
    {
        op_code cod_op = recibir_operacion(socket);

        if(cod_op==HANDSHAKE_ERROR || cod_op==-1) break; 

        switch (cod_op)
        {
            case FIN_IO_STDIN:
            {
                uint32_t pid_obtenido = recv_pid(socket);

                pthread_mutex_lock(&mtx_block);
                t_pcb* proceso_encontrado = (t_pcb*) obtener_elemento(l_block,por_pid,&pid_obtenido);
                pthread_mutex_unlock(&mtx_block);

                pthread_mutex_lock(&mtx_ios);
                bool io_valida = (io_actual->proceso_actual != NULL && io_actual->proceso_actual->pid == pid_obtenido);
                pthread_mutex_unlock(&mtx_ios);

                if(proceso_encontrado != NULL && io_valida){
                    atender_siguiente_en_espera(io_actual);

                    proceso_encontrado->consumiendo_io = false;

                    t_cxt_std *contexto_del_proceso=(t_cxt_std*)proceso_encontrado->contexto_io;

                    t_pedido_km *pedido = malloc(sizeof(t_pedido_km));
                    memset(pedido, 0, sizeof(t_pedido_km));
                    pedido->pid = pid_obtenido;

                    char* texto_recibido = recv_string(socket);
                    if(texto_recibido == NULL){
                        log_warning(logger, "El texto recibido de IO STDIN es NULL. Se asignará string vacío");
                        pedido->caracteres_leidos = string_duplicate("");
                    }else{
                        pedido->caracteres_leidos = texto_recibido;
                    }

                    pedido->direc_fisica = contexto_del_proceso->direc_fisica;

                    log_debug(logger,"## (%u) Finalizó IO, no pasa a READY falta guardarlos en memoria",pid_obtenido);
                    enviar_KM(SYSCALL_STDIN,pedido); //no paso a ready hasta que km me confirme

                    free(pedido->caracteres_leidos);
                    free(pedido);
                }

                else if (proceso_encontrado == NULL)
                {
                    log_warning(logger, "IO %d finalizó, pero el PID %d no está en la cola de block/susp_block", socket, pid_obtenido);
                    liberar_io(io_actual); // Dejamos la interfaz lista para el siguiente proceso
                }
                else
                {
                    // ... (Tu lógica original de advertencia/pasar_a_exit para inconsistencias)
                    log_warning(logger,"Inconsistencia: IO %d no trabaja con el pid %d", socket, pid_obtenido);
                }
                
                break;
            }
            case FIN_IO_SLEEP:
            case FIN_IO_STDOUT:{
                uint32_t pid_obtenido = recv_pid(socket);
                
                pthread_mutex_lock(&mtx_ios);
                bool io_valida = (io_actual->proceso_actual != NULL && io_actual->proceso_actual->pid == pid_obtenido);
                pthread_mutex_unlock(&mtx_ios);

                if(io_valida)
                {
                    pthread_mutex_lock(&mtx_block);
                    t_pcb* proceso_extraido = (t_pcb*) extraer_elemento(l_block, por_pid, &pid_obtenido);
                    pthread_mutex_unlock(&mtx_block);

                    atender_siguiente_en_espera(io_actual);
                    
                    if(proceso_extraido != NULL){

                        proceso_extraido->consumiendo_io = false;

                        if(proceso_extraido->h_espera != 0)
                        {
                            pthread_cancel(proceso_extraido->h_espera);
                            log_info(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso_extraido->pid);
                        }

                        if(proceso_extraido->contexto_io != NULL)
                        {
                            free(proceso_extraido->contexto_io);
                            proceso_extraido->contexto_io = NULL;
                        }
                        
                        
                        if(proceso_extraido->estado==BLOCK){
                            log_info(logger,"## (%d) Finalizó IO, pasa a READY",pid_obtenido);
                            //io_actual->estado = LIBRE;
                            pasar_a_ready(proceso_extraido);
                        }else if(proceso_extraido->estado==SUSP_BLOCK){ //mediano-plazo
                            log_info(logger,"## (%d) Finalizó IO, pasa a SUSP-READY",pid_obtenido);
                            pasar_a_susp_ready(proceso_extraido);
                        }
                    }
                    else
                    {
                        log_warning(logger, "La IO %s finalizó, pero el proceso %d ya no existe o fue movido", cod_op_a_string(cod_op), pid_obtenido);
                    }
                }
                    
                else{
                    log_warning(logger,"No se encuentra registrado que IO %d trabaja con el pid %d recibido",socket,pid_obtenido);
                    pthread_mutex_lock(&mtx_block);
                    t_pcb* proceso_obtenido = obtener_elemento(l_block,por_pid,&pid_obtenido);
                    pthread_mutex_unlock(&mtx_block);
                    if(proceso_obtenido!=NULL){
                        pasar_a_exit(proceso_obtenido,"Inconsistencia, proceso que no pidió IO STDOUT/SLEEP"); //NULL xq no hay CPU que esta trabajando ya que es FIN_IO
                    }
                    
                }
                break;
            }
            default:
            {
                log_error(logger, "Operacion desconocida desde IO socket %d", socket);
                break;
            }
        }
    }
        
        log_debug(logger, "IO desconectada, socket %d", socket);
        
        //preparamos datos para liberarlo
        t_pcb *proceso_afectado=NULL;
        uint32_t pid_afectado = 0;
        // pthread_mutex_lock(&mtx_ios);
        // pthread_mutex_unlock(&mtx_ios);
        pthread_mutex_lock(&mtx_ios);
        bool io_tiene_proc_asignado = io_actual->proceso_actual != NULL;
        if(io_tiene_proc_asignado){
            pid_afectado = io_actual->proceso_actual->pid;
        }
        pthread_mutex_unlock(&mtx_ios);

        if(io_tiene_proc_asignado){ 
            // uint32_t pid_afectado = io_actual->proceso_actual->pid;
            pthread_mutex_lock(&mtx_block);
            proceso_afectado= extraer_elemento(l_block,por_pid,&pid_afectado);
            pthread_mutex_unlock(&mtx_block);
            
            if(proceso_afectado != NULL)
            {
                pasar_a_exit(proceso_afectado,"desconexión de io");
                
            }else{
                log_warning(logger,"El proceso no esta en la lista de bloqueados");
            }
        }
        pthread_mutex_lock(&mtx_ios);
        t_io* io_desconectada= extraer_elemento(ios_conectadas,por_io,io_actual);
        pthread_mutex_unlock(&mtx_ios);

        free(io_desconectada);
        close(socket);
        
        return NULL;
}

void liberar_io(t_io *io_actual){
    log_debug(logger,"La io %s se libera, deja el pid %d",cod_op_a_string(io_actual->tipo),io_actual->proceso_actual->pid);
    pthread_mutex_lock(&mtx_ios);
    io_actual->estado=LIBRE;
    io_actual->proceso_actual=NULL;
    pthread_mutex_unlock(&mtx_ios);
}

void atender_siguiente_en_espera(t_io *io_actual){
    pthread_mutex_lock(&mtx_ios);
    op_code operacion = io_actual->tipo;
    pthread_mutex_unlock(&mtx_ios);

    liberar_io(io_actual);
    // buscamos al 1er proceso que este esperando esa peticion
    pthread_mutex_lock(&mtx_block);
    t_pcb *proceso_solicitante = obtener_elemento(l_block, por_operacion_no_atendida, &operacion);
    pthread_mutex_unlock(&mtx_block);
    if(proceso_solicitante!=NULL){
        log_debug(logger,"EL proceso %d es el siguiente en espera: %s",proceso_solicitante->pid,cod_op_a_string(operacion));
        enviar_IO(operacion,proceso_solicitante);
    }
}

void restaurar_proceso_consumidor(t_pcb *proceso_consumidor){
    log_debug(logger,"A restaurar proceso %d con h_espera: %ld",proceso_consumidor->pid,proceso_consumidor->h_espera);
    if(proceso_consumidor != NULL && proceso_consumidor->h_espera != 0){
        //cancelamos su h_espera
        pthread_cancel(proceso_consumidor->h_espera);
        log_info(logger,"## (%d) Temporizador de suspension cancelado a tiempo",proceso_consumidor->pid);
        
        //vaciamos su contexto_io
        if(proceso_consumidor->contexto_io != NULL){
            free(proceso_consumidor->contexto_io);
            proceso_consumidor->contexto_io = NULL;
        }

        //lo pasamos a ready o susp_ready
        if(proceso_consumidor->estado==BLOCK){
            log_info(logger,"## (%d) Finalizó IO, pasa a READY",proceso_consumidor->pid);
            proceso_consumidor->consumiendo_io=false;
            pasar_a_ready(proceso_consumidor);
        }else if(proceso_consumidor->estado==SUSP_BLOCK){ //mediano-plazo
            log_info(logger,"## (%d) Finalizó IO, pasa a SUSP-READY",proceso_consumidor->pid);
            pasar_a_susp_ready(proceso_consumidor);
        }
    }else{
        log_warning(logger,"el proceso no está en l_block");
    }
}