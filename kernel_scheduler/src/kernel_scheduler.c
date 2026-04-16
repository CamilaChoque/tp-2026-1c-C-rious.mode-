#include "../include/kernel_scheduler.h"

int socket_servidor;
int socket_kernel_memory;
int socket_cpu;
int socket_memory_stick;
int socket_swap;
int socket_io;

t_config* config;
t_log* logger;
t_log_level log_level;

char* puerto;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* puerto_cpu;



int main(int argc, char* argv[]) {

    saludar("kernel_scheduler");
    
    obtener_config(); // el config obtiene el log_level que usa el logger y el puerto que se usa en socket_servidor.
    logger = iniciar_logger();
    if(logger==NULL){
        perror("No se puede crear el logger");
        return EXIT_FAILURE;
    }
    
    socket_servidor = iniciar_servidor(puerto);
    socket_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);
    if(socket_kernel_memory == -1){
        log_error(logger, "No se pudo conectar a kernel_memory");
        return EXIT_FAILURE;
    }    
    log_info(logger, "## Conectado a Kernel Memory");


    log_info(logger,"Servidor listo para recibir cliente");


        while (1) {
            int socket_cliente = esperar_conexion(socket_servidor);

            if(socket_cliente!=-1){
                pthread_t hilo_cliente; //crea un hilo generico

                int* socket_cliente_hilo=malloc(sizeof(int)); // creo que seria mejor llamarlo socket_hilo_cliente
                *socket_cliente_hilo=socket_cliente;

                int result = pthread_create(&hilo_cliente,NULL,atender_cliente,socket_cliente_hilo);
                pthread_detach(hilo_cliente); //manejamos a los hilos de forma independiente y que cuando terminen su trabajo se liberen sus recursos
                if(result!=0){
                    perror("Error creando hilo");
                    close(socket_cliente);
                    free(socket_cliente_hilo);
                    return EXIT_FAILURE;
                }
            }
    }
        // config_destroy(config);
        // log_destroy(logger);

        // Por ahora estas lineas no sirven, podria implementar un apagado del sistema operativo, en ese caso si me servirian, pensarlo para mas adelante.
        return 0;
}

t_config* obtener_config(){
    config = config_create("kernel_scheduler.config");

    if (config == NULL ){
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    puerto = config_get_string_value(config,"PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

    printf("Config cargado correctamente.\n");

    return config;
}



void* atender_cliente(void* arg){
    int socket_cliente = *(int*)arg;
    free(arg);

    int cod_op = recibir_operacion(socket_cliente);

    while(cod_op != HANDSHAKE_ERROR){

        switch (cod_op){

                case CPU:{

                    log_info(logger,"## CPU <ID> Conectada"); //aca esta harcodeado, deberia poner el ID REAL, luego se arreglara.

                    t_paquete* respuesta = crear_paquete(HANDSHAKE_OK);
                    enviar_paquete(respuesta, socket_cliente);
                    eliminar_paquete(respuesta);

                    pthread_t hilo_cpu;
                    int* socket_cpu_hilo = malloc(sizeof(int));
                    *socket_cpu_hilo = socket_cliente;                    
                    pthread_create(&hilo_cpu, NULL, atender_cpu, socket_cpu_hilo);
                    pthread_detach(hilo_cpu);

                    break;
                }

                case IO:{

                    log_info(logger,"## IO <ID> Conectada");

                    t_paquete* respuesta = crear_paquete(HANDSHAKE_OK);
                    enviar_paquete(respuesta, socket_cliente);
                    eliminar_paquete(respuesta);

                    pthread_t hilo_io;
                    int* socket_io_hilo = malloc(sizeof(int));
                    *socket_io_hilo = socket_cliente;
                    pthread_create(&hilo_io, NULL, atender_io, socket_io_hilo);
                    pthread_detach(hilo_io);

                    break;
                }
                default:{
                    log_error(logger,"Operacion desconocida.");
                    break;
                }
   // falta agregar si te llegan codigos que fuera de los de tipo CPU o IO.
            }
            cod_op = recibir_operacion(socket_cliente);
    }
    close(socket_cliente);
    return NULL;
    // Revisar como atender todas los mensajes de los modulos, no sirve en las syscall, porque no llevan el cod_op.
}

void* atender_cpu(void* arg){
    int socket = *(int*)arg;

    log_info(logger, "Se conecto cpu al kernel.");
    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);
    free(arg);
    close(socket);
    return NULL;
}



void* atender_io(void* arg){
    int socket = *(int*)arg;

    log_info(logger, "Se conecto io al kernel.");
    log_info(logger, "Se conecto io al kernel en socket %d", socket);
    free(arg);
    close(socket);
    return NULL;
}

t_log* iniciar_logger(void){
    t_log* nuevo_log;

    nuevo_log = log_create("./kernel.log","KERNEL",true,log_level);

    if(nuevo_log == NULL){
        printf("ERROR creando logger.\n");
        exit(EXIT_FAILURE);
    }

    printf("Logger conectado correctamente.\n");

    return nuevo_log;
}






    // socket_cpu = esperar_conexion(socket_servidor);
    // log_info(logger,"Se conecto cpu al kernel.");
    // socket_memory_stick = esperar_conexion(socket_servidor);
    // log_info(logger,"Se conecto memory stick al kernel.");
    // socket_swap = esperar_conexion(socket_servidor);
    // log_info(logger,"Se conecto swap al kernel.");
    // socket_io = esperar_conexion(socket_servidor);
    // log_info(logger,"Se conecto io al kernel.");


    //Este es un monohilo que compila, lo guardo como alternativa en caso de que no consiga hacer los multihilos.



// void* aceptar_conexiones(void* arg) {
//     while(1) {
//         int socket_cliente = esperar_conexion(socket_servidor);

//         int tipo = recibir_tipo(socket_cliente); // tenés que implementarlo

//         switch(tipo) {
//             case CPU:
//                 socket_cpu = socket_cliente;
//                 log_info(logger, "Se conecto CPU");
//                 break;
//             case MEMORY_STICK:
//                 socket_memory_stick = socket_cliente;
//                 log_info(logger, "Se conecto Memory Stick");
//                 break;
//             case SWAP:
//                 socket_swap = socket_cliente;
//                 log_info(logger, "Se conecto Swap");
//                 break;
//             case IO:
//                 socket_io = socket_cliente;
//                 log_info(logger, "Se conecto IO");
//                 break;
//         }
//     }
// }



// No sirve, necesito el handshake para saber el tipo, usando el enum de protocolo.h,
// ya con eso seria hasta mejor que los hilos actuales, ya que no se pisarian ni usarian a la par el esperar_servidor





    //     int* socket_cliente_hilo = malloc(sizeof(int)); 
    //     *socket_cliente_hilo = socket_cliente;

    //     switch(cod_op) {
    //         case CPU: // aca saque la linea del socket_cpu para evitar que un 2do cpu sobreescriba la conexion con el primer cpu.
    //                   // Aun no entiendo como arreglarlo, porque si saco esta linea, entonces puedo conectar multiples cpu sin pisarse, pero pierdo la capacidad de mandar un mensaje a los cpu, creo que la solucion es usar un recv, pero me falta confirmar.
    //             pthread_create(&hilo_cpu, NULL, atender_cpu, socket_cliente_hilo);
    //             pthread_detach(hilo_cpu);
    //             break;

    //         case IO:
    //             socket_io = socket_cliente;
    //             pthread_create(&hilo_io, NULL, atender_io, socket_cliente_hilo);
    //             pthread_detach(hilo_io);
    //             break;

    //         case MEMORY_STICK:
    //             socket_memory_stick = socket_cliente;
    //             pthread_create(&hilo_memory_stick, NULL, atender_memory_stick, socket_cliente_hilo);
    //             pthread_detach(hilo_memory_stick);
    //             break;

    //         case SWAP:
    //             socket_swap = socket_cliente;
    //             pthread_create(&hilo_swap, NULL, atender_swap, socket_cliente_hilo);
    //             pthread_detach(hilo_swap);
    //             break;
    //         default:
    //             free(socket_cliente_hilo); 
    //             break;    
    //     }
    // }  





// void* atender_memory_stick(void* arg) {
//     int socket = *(int*)arg;

//     log_info(logger, "Se conecto memory stick al kernel.");
//     log_info(logger, "Se conecto memory stick al kernel en socket %d", socket);
//     close(socket);
//     return NULL;
// }

// void* atender_swap(void* arg) {
//     int socket = *(int*)arg;

//     log_info(logger, "Se conecto swap al kernel.");
//     log_info(logger, "Se conecto swap al kernel en socket %d", socket);
//     close(socket);
//     return NULL;
// }


// SON LOS ATENDER DE LOS MODULOS QUE NO TIENEN RELACION DIRECTA CON EL KERNEL_SCHEDULER, EN CASO DE QUE SI TENGAN RELACION PODES SUBIRLOS CON LOS DEMAS Y AJUSTAR EL ATENDER_CLIENTE PARA QUE LOS TOME.














        //     case CPU:
        //         atender_cpu(&socket_cliente); 
        //         log_info(logger,"## CPU <ID> Conectada");break;
        //     case MEMORY_STICK:
        //         atender_io(&socket_cliente);
        //         log_info(logger,"## Memory Stick de <TAMANIO> Conectada");break;
        //     case -1:
        //         log_error(logger,"El cliente se desconecto");break;
        //     default:
        //         log_error(logger,"Operacion desconocida");
        //         close(socket_cliente);
        //         return NULL;
        //      }
        // }