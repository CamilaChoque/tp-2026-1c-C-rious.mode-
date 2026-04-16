#include "../include/kernel_scheduler.h"

int socket_servidor;

int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");    
    obtener_config();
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
                pthread_t hilo_cliente;
                int* socket_cliente_hilo=malloc(sizeof(int));
                *socket_cliente_hilo=socket_cliente;
                int result = pthread_create(&hilo_cliente,NULL,atender_cliente,socket_cliente_hilo);
                pthread_detach(hilo_cliente);
                if(result!=0){
                    perror("Error creando hilo");
                    close(socket_cliente);
                    free(socket_cliente_hilo);
                    return EXIT_FAILURE;
                }
            }
    }
        return 0;
}

t_config* obtener_config();
void* atender_cliente();
void* atender_cpu();
void* atender_io();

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





//         void conectar_kernel_memory()
// {
//     socket_kernel_memory = crear_conexion(configuraciones->ip_kernel_memory, configuraciones->puerto_kernel_memory);
//     if (socket_kernel_memory == -1)
//     {
//         log_error(logger, "No se pudo conectar con el kernel memory");
//         exit(1);
//     }
//     // Hago el handshake enviando el código del módulo al kernel memory
//     op_code presentacion = MEMORY_STICK; // send no toma MEMORY_STICK, necesita un puntero, por eso cree esta variable para usarla en el send, vi que en IO hacian lo mismo, si se encuentra una mejor manera, se puede cambiar, tomar en cuenta si los demas lo hacen igual.
//     send(socket_kernel_memory, &presentacion, sizeof(op_code), 0);
//     log_info(logger, "Conectado con el kernel memory");
// }



// Usar esto como referencia para usar el handshake con el kernel_memory, es lo que usa memory_stick para hacer el handshake