#include "../include/kernel_scheduler.h"

int main(int argc, char *argv[])
{

    saludar("kernel_scheduler");
    inicializar();

    //
    pthread_t h_planificador;
    pthread_create(&h_planificador,NULL,(void*)ejecutar_proceso,NULL);
    pthread_detach(h_planificador);

    while (1)
    {
        int socket_cliente = esperar_conexion(socket_servidor);
        if (socket_cliente != -1)
        {
            void aceptar_conexion(int socket_cliente);
        }
    }
    return 0;
}

