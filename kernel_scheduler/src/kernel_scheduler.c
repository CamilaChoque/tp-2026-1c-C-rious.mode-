#include "../include/kernel_scheduler.h"

void obtener_config(void);

void* atender_cpu(void* arg);
void* atender_memory_stick(void* arg);
void* atender_swap(void* arg);
void* atender_io(void* arg);

t_log* logger;
int socket_servidor;
int socket_kernel_memory;
int socket_cpu;
int socket_memory_stick;
int socket_swap;
int socket_io;

t_config* config;
t_log_level log_level;

char* puerto_escucha;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* puerto_cpu;

pthread_t hilo_cpu;
pthread_t hilo_memory_stick;
pthread_t hilo_swap;
pthread_t hilo_io;


int main(int argc, char* argv[]) {
    saludar("kernel_scheduler");
    obtener_config();

    logger = log_create("kernel.log","KERNEL",true,log_level);
    socket_servidor = iniciar_servidor(puerto_escucha);
    // socket_kernel_memory = crear_conexion(ip_kernel_memory,puerto_kernel_memory);

    while (1) {
        int socket_cliente = esperar_conexion(socket_servidor);
        int cod_op = recibir_operacion(socket_cliente);
        int* socket_ptr = malloc(sizeof(int)); 

        *socket_ptr = socket_cliente;

        switch(cod_op) {
            case CPU: // aca saque la linea del socket_cpu para evitar que un 2do cpu sobreescriba la conexion con el primer cpu.
                      // Aun no entiendo como arreglarlo, porque si saco esta linea, entonces puedo conectar multiples cpu sin pisarse, pero pierdo la capacidad de mandar un mensaje a los cpu, creo que la solucion es usar un recv, pero me falta confirmar.
                pthread_create(&hilo_cpu, NULL, atender_cpu, socket_ptr);
                break;

            case IO:
                socket_io = socket_cliente;
                pthread_create(&hilo_io, NULL, atender_io, socket_ptr);
                break;

            case MEMORY_STICK:
                socket_memory_stick = socket_cliente;
                pthread_create(&hilo_memory_stick, NULL, atender_memory_stick, socket_ptr);
                break;

            case SWAP:
                socket_swap = socket_cliente;
                pthread_create(&hilo_swap, NULL, atender_swap, socket_ptr);
                break;
            default:
                free(socket_ptr); 
                break;    
        }
    }

    return 0;
}



void obtener_config(){
    config = config_create("kernel_scheduler.config");
    puerto_escucha = config_get_string_value(config,"PUERTO_ESCUCHA");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");

	if (config == NULL ){
		perror("No se pudo cargar el config.");
		exit(EXIT_FAILURE);
	}
}


void* atender_cpu(void* arg) {
    int socket = *(int*)arg;
    free(arg);

    log_info(logger, "Se conecto cpu al kernel.");
    log_info(logger, "Se conecto cpu al kernel en socket %d", socket);
    close(socket);
    return NULL;
}


void* atender_memory_stick(void* arg) {
    int socket = *(int*)arg;
    free(arg);

    log_info(logger, "Se conecto memory stick al kernel.");
    log_info(logger, "Se conecto memory stick al kernel en socket %d", socket);
    close(socket);
    return NULL;
}

void* atender_swap(void* arg) {
    int socket = *(int*)arg;
    free(arg);

    log_info(logger, "Se conecto swap al kernel.");
    log_info(logger, "Se conecto swap al kernel en socket %d", socket);
    close(socket);
    return NULL;
}

void* atender_io(void* arg) {
    int socket = *(int*)arg;
    free(arg);

    log_info(logger, "Se conecto io al kernel.");
    log_info(logger, "Se conecto io al kernel en socket %d", socket);
    close(socket);
    return NULL;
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