#include "../include/kernel_scheduler.h"

t_list *cpus_conectadas;
t_list *ios_conectadas;
t_list *lista_global_mutex;
pthread_mutex_t mtx_ios;
sem_t sem_proceso_creado;

int main(int argc, char *argv[])
{

    saludar("kernel_scheduler");
    inicializar(argv[1]); // arma las conexiones, inicializa loggers, config y empieza el 1er proceso
    log_info(logger, "Servidor listo para recibir cliente");

    sem_init(&sem_proceso_creado, 0, 0);

    // creamos un hilo que mande a ready el primer proceso creado como NEW y despues si llegan mas proceso en NEW pasa aca
    pthread_t h_planificador_largo_plazo;
    pthread_create(&h_planificador_largo_plazo, NULL, (void *)planificador_largo_plazo, NULL);
    pthread_detach(h_planificador_largo_plazo);

    // creamos un hilo que mande a ejeucta el primer proceso creado y despues si llegan mas proceso en ready tambien los ejecute
    pthread_t h_planificador_corto_plazo;
    pthread_create(&h_planificador_corto_plazo, NULL, (void *)planificador_corto_plazo, NULL);
    pthread_detach(h_planificador_corto_plazo);
    // creado asi xq si ponho un while(1) nunca ira al next while(1)

    // creamos un hilo que mande a ejeucta el primer proceso creado y despues si llegan mas proceso en ready tambien los ejecute
    /*pthread_t h_planificador_mediano_plazo;
    pthread_create(&h_planificador_mediano_plazo, NULL, (void *)planificador_mediano_plazo, NULL);
    pthread_detach(h_planificador_mediano_plazo);*/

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
