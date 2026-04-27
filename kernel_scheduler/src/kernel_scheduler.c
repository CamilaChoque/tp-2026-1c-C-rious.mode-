#include "../include/kernel_scheduler.h"

t_list* cpus_conectadas;
t_list* ios_conectadas;
int main(int argc, char *argv[])
{

    saludar("kernel_scheduler");
    inicializar(argv[2]);
    log_info(logger, "Servidor listo para recibir cliente");

    //
    pthread_t h_planificador;
    pthread_create(&h_planificador,NULL,(void*)planificador_corto_plazo,NULL);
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

// #include "../include/kernel_scheduler.h"

// t_list* cpus_conectadas;
// t_list* ios_conectadas;
// int main(int argc, char *argv[])
// {

//     saludar("kernel_scheduler");
//     inicializar(argv[2]); //arma las conexiones, inicializa loggers, config y empieza el 1er proceso
//     log_info(logger, "Servidor listo para recibir cliente");

//     //creamo un hilo que mande a ready el primer proceso creado como NEW y despues si llegan mas proceso en NEW pasa aca
//     pthread_t h_planificador_largo_plazo;
//     pthread_create(&h_planificador_largo_plazo,NULL,(void*)planificador_largo_plazo,NULL);
//     pthread_detach(h_planificador_largo_plazo);
    
    
//     //creamo un hilo que mande a ejeucta el primer proceso creado y despues si llegan mas proceso en ready tambien los ejecute
//     pthread_t h_planificador_corto_plazo;
//     pthread_create(&h_planificador_corto_plazo,NULL,(void*)planificador_corto_plazo,NULL);
//     pthread_detach(h_planificador_corto_plazo);
//     //creado asi xq si ponho un while(1) nunca ira al next while(1)

//     //en resolver bloqueo tiene un semaforo, es decir, se ejecuta simepre y cuando haya proceso bloqueados
//     pthread_t h_manejar_bloqueo;
//     pthread_create(&h_manejar_bloqueo,NULL,(void*)resolver_bloqueo,NULL);
//     pthread_detach(h_manejar_bloqueo);
    

//     while (1)
//     {
//         int socket_cliente = esperar_conexion(socket_servidor);
//         if (socket_cliente != -1)
//         {
//             log_info(logger, "Nueva conexión recibida en socket: %d", socket_cliente);
//             aceptar_conexion(socket_cliente);
//         }
//     }
//     return 0;
// }