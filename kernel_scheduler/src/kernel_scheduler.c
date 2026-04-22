#include "../include/kernel_scheduler.h"

int main(int argc, char *argv[])
{
    //declaraciones
    char* path=argv[2];
    
    //comunicacion
    saludar("kernel_scheduler");
    inicializar(argv[2]);
    log_info(logger, "Servidor listo para recibir cliente");
    while (1)
    {
        int socket_cliente = esperar_conexion(socket_servidor);
        if (socket_cliente != -1)
        {
            log_info(logger, "Nueva conexión recibida en socket: %d", socket_cliente);
            aceptar_conexion(socket_cliente);
        }
    }

    //primer proceso
    crear_primer_proceso(path);
    return 0;
}

void crear_primer_proceso(char* path){
    //op_code CREAR_PROCESO
}