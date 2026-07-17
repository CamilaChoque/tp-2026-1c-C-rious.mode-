#include "../include/kernel_scheduler.h"
#include "../include/config_kernel_scheduler.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"
t_list *cpus_conectadas;
t_list *ios_conectadas;
pthread_mutex_t mtx_ios;
pthread_t h_planificador_largo_plazo;
pthread_t h_planificador_corto_plazo;

int main(int argc, char *argv[])
{
    saludar("kernel_scheduler");
    inicializar(argv[1]); // arma las conexiones, inicializa loggers, config y empieza el 1er proceso
    log_debug(logger, "Servidor listo para recibir cliente");

    //sem_init(&sem_proceso_creado, 0, 0);

    // creamos un hilo que mande a ready el primer proceso creado como NEW y despues si llegan mas proceso en NEW pasa aca
    
    pthread_create(&h_planificador_largo_plazo, NULL, (void *)planificador_largo_plazo, NULL);
    //pthread_detach(h_planificador_largo_plazo);

    // creamos un hilo que mande a ejeucta el primer proceso creado y despues si llegan mas proceso en ready tambien los ejecute
    
    pthread_create(&h_planificador_corto_plazo, NULL, (void *)planificador_corto_plazo, NULL);
    //pthread_detach(h_planificador_corto_plazo);
    // creado asi xq si ponho un while(1) nunca ira al next while(1)



    while (1)
    {
        signal(SIGINT, fin_programa);
        int socket_cliente = esperar_conexion(socket_servidor);

        if (socket_cliente != -1)
        {
            log_info(logger, "Nueva conexión recibida en socket: %d", socket_cliente);
            aceptar_conexion(socket_cliente);
        }
        
    }
    return 0;
}

void fin_programa(int valor){
    
    /*if (queue_algorithms != NULL) {
        string_array_destroy(queue_algorithms); // Macro de las commons para romper char**
    }*/
    
    pthread_cancel(h_planificador_largo_plazo);
    pthread_cancel(h_planificador_corto_plazo);
    pthread_cancel(h_memory);

    if (socket_servidor != -1) close(socket_servidor);
    if (socket_kernel_memory != -1) close(socket_kernel_memory);
    
    pthread_join(h_planificador_largo_plazo, NULL); // El join sí limpia la memoria en el acto
    pthread_join(h_planificador_corto_plazo, NULL);

    liberar_estructuras(fin_por_programa);

    /*config_destroy(config);
    log_destroy(logger);*/
    exit(0);
}
