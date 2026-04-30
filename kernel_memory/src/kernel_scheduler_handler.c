#include "../include/handlers.h"

/*funcion CrearProceso recibir un PID, un PATH y el directorio, va a crear un pcb_memory 
auxiliar, le va a inicializar en cero los registros, le asigna el PID y al 
auxiliar.instruccion = ObtenerInstrucciones. Retorna auxiliar*/
pthread_mutex_t mutex_procesos;
/**
 * @brief crea un proceso 
 * 
 * @param pid del proceso
 * @param path en el que se encuentran sus instrucciones
 * @param directorio variable global
 * @param logger 
 * @return t_pcb_memoria* 
 */
t_pcb_memoria* crear_proceso(uint32_t pid, char* path, char* directorio, t_log* logger)
{
    t_pcb_memoria* auxiliar = malloc(sizeof(t_pcb_memoria));
    auxiliar->pid = pid;
    memset(&(auxiliar->registros), 0, sizeof(t_registros));
    auxiliar->instrucciones = obtener_instrucciones(path, directorio);
     //auxiliar->tabla_segmentos = NULL;
    log_info(logger, "## PID: %u - Proceso Creado", pid);
    return auxiliar;
}

/*send al kernel scheduler que esta listo lo del PID 0*/
/**
 * @brief hace el envio de un op_code
 * 
 * @param socket_cliente a quien se lo envia
 * @param codigo el op_code
 */
void enviar_op_code(int socket_cliente, op_code codigo){
    int bytes_enviados = send(socket_cliente, &codigo, sizeof(op_code), 0);
    if (bytes_enviados == -1) {
        perror("ERROR: No se pudo enviar el codigo de operación");
    } 
}

/*void enviar_proceso_listo(uint32_t pid)
{
    t_paquete* paquete = crear_paquete(PROCESO_LISTO);
    crear_buffer(paquete);
    agregar_a_paquete(paquete, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_scheduler);
       
}*/
//obtiene el proceso por pid 
t_pcb_memoria* buscar_en_lista_por_pid (t_list* lista_de_procesos, uint32_t pid_buscado){
    
    pthread_mutex_lock(&mutex_procesos);
    int cantidad_procesos = list_size(lista_de_procesos);
    for (int i = 0; i < cantidad_procesos; i++) {
        t_pcb_memoria* pcb_actual = list_get(lista_de_procesos, i);

        if (pcb_actual->pid == pid_buscado) {
            pthread_mutex_unlock(&mutex_procesos);
            return pcb_actual; 
        }
    }
    pthread_mutex_unlock(&mutex_procesos);
    return NULL;
}
 



