#include "../include/kernel_memory.h"
int socket_servidor;
int socket_cpu;
int socket_memory_stick;
int socket_kernel_scheduler;
int socket_swap;
char* puerto;
t_config* config;
t_log* logger_;
t_log_level log_level;


int main(int argc, char* argv[]) {
    /*declaraciones*/
    int id_hilo=0;
    


    /*archivos de configuracion*/
    obtener_config();
    logger_=iniciar_logger();
    if(logger_==NULL){
        perror("No se puede crear el logger");
        return EXIT_FAILURE;
    }

    
    socket_servidor=iniciar_servidor(puerto);
    log_info(logger_,"Servidor listo para recibir cliente");

     /*comunicacion-monohilo*/
    /*socket_cpu=esperar_conexion(socket_servidor,logger);
    log_info(logger,"## CPU <ID> Conectada");
    socket_memory_stick=esperar_conexion(socket_servidor,logger);
    log_info(logger,"## Memory Stick de <TAMANIO> Conectada");
    socket_kernel_scheduler=esperar_conexion(socket_servidor,logger);
    log_info(logger,"## Kernel Scheduler Conectado - FD del socket: <FD_DEL_SOCKET>");
    socket_swap=esperar_conexion(socket_servidor,logger);
    log_info(logger,"## Swap Conectada");*/

    while(1){
        int socket_cliente=esperar_conexion(socket_servidor);
        if(socket_cliente!=-1){
            pthread_t hilo_cliente; //crea un hilo generico
            int* socket_cliente_hilo=malloc(sizeof(int));
            *socket_cliente_hilo=socket_cliente;

            int result = pthread_create(&hilo_cliente,NULL,(void*)atender_cliente,socket_cliente_hilo);
            pthread_detach(hilo_cliente); //manejamos a los hilos de forma independiente y que cuando terminen su trabajo se liberen sus recursos
            if(result!=0){
                perror("Error creando hilo");
                return EXIT_FAILURE;
            }
            id_hilo++;
        }
    }

    

    //desturir logger y config
    config_destroy(config);
    log_destroy(logger_);

    //desturir logger y config
    config_destroy(config);
    log_destroy(logger_);
    return 0;
}

void atender_cliente(void* arg){
    int socket_cliente = *(int*)arg;
    free(arg); //xq no lo usaremos mas
    while(1){ //handshake
        int cod_op = recibir_operacion(socket_cliente);
        switch (cod_op){
            case CPU: log_info(logger_,"## CPU <ID> Conectada");break;
            case MEMORY_STICK: log_info(logger_,"## Memory Stick de <TAMANIO> Conectada");break;
            case KERNEL_SCHEDULER: log_info(logger_,"## Kernel Scheduler Conectado - FD del socket: <FD_DEL_SOCKET>");break;
            case -1: log_error(logger_,"El cliente se desconecto");break;
            default: log_error(logger_,"Operacion desconocida");
        }
    }
        close(socket_cliente);
}


t_log* iniciar_logger(void){
    t_log* nuevo_log;
    
    nuevo_log=log_create("kernel_memory.log","KERNEL_MEMORY",true,log_level);
    //nuevo_log=log_create("kernel_memory.log","KERNEL_MEMORY",true,LOG_LEVEL_INFO);
    return nuevo_log;
}

t_config* obtener_config(){
    config=config_create("kernel_memory.config");
    puerto=config_get_string_value(config,"PUERTO_KERNEL_MEMORY");
    //log_level=log_level_from_string(config,"LOG_LEVEL"); - NO ME FUNCIONA probar luego
    log_level=log_level_from_string(config_get_string_value(config,"LOG_LEVEL")); 
    
}