#include <../include/cpu.h>

/*typedef struct {
    int socket;
    char* ip;
    int puerto;}
   
     ver bien si es necesario */



int socket_kernel_scheduler;
int socket_kernel_memory;
t_list* lista_memory_sticks;
t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_scheduler;
int puerto_kernel_scheduler;
char* ip_kernel_memory;
int puerto_kernel_memory;



int main(int argc, char* argv[]) {
    saludar("cpu");
    obtener_configuracion();



    logger= log_create("cpu.log", "CPU",true,log_level);

    if (logger == NULL)
    {
        printf("No se pudo loggear\n");
        exit(1);
    }

    log_info(logger, "Logger iniciado");


    //memory sticks
    lista_memory_sticks = list_create();
    if (lista_memory_sticks == NULL)
    {
        log_error(logger, "No se pudo crear la lista de Memory Sticks");
        exit(1);
    }
    log_info(logger, "Lista de Memory Sticks inicializada");

    //kernel scheduler
    socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1)
    {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(1);
    }
    log_info(logger, "Conectado a Kernel Scheduler");


    //kernel memory 
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1)
    {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(1);
    }
    log_info(logger, "Conectado a Kernel Memory");


    

    log_info(logger, "CPU lista");
    return 0;
}



void ObtenerConfig(){
    config = config_create("cpu.config");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_int_value(config, "PUERTO_KERNEL_SCHEDULER");
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_int_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));

}
