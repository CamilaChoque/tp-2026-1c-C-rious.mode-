#include "../include/kernel_scheduler.h"

int main(int argc, char *argv[])
{
    saludar("kernel_scheduler");
    inicializar(argv[2]);
    while (1)
    {
        int socket_cliente = esperar_conexion(socket_servidor);
        if (socket_cliente != -1)
        {
            aceptar_conexion(socket_cliente);
        }
    }
    return 0;
}
