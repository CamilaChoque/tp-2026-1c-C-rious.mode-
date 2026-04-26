#include "../include/kernel_scheduler.h"

t_list* cpus_conectadas;
t_list* ios_conectadas;
int main(int argc, char *argv[])
{

    saludar("kernel_scheduler");
    inicializar(argv[2]); //arma las conexiones, inicializa loggers, config y empieza el 1er proceso
    log_info(logger, "Servidor listo para recibir cliente");

    //creamo un hilo que mande a ejeucta el primer proceso creado y despues si llegan mas proceso en ready tambien los ejecute
    pthread_t h_planificador;
    pthread_create(&h_planificador,NULL,(void*)pasar_a_exec,NULL);
    pthread_detach(h_planificador);

    while (1)
    {
        int socket_cliente = esperar_conexion(socket_servidor);
        if (socket_cliente != -1)
        {
            log_info(logger, "Nueva conexión recibida en socket: %d", socket_cliente);
            aceptar_conexion(socket_cliente);
        }
    }
    return 0;
}

