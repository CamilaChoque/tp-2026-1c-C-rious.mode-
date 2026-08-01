#include "../include/kernel_scheduler.h"
#include "../include/config_kernel_scheduler.h"
#include "../include/evaluaciones.h"
#include "../include/procesos.h"
#include "../include/conectividad.h"

t_list *cpus_conectadas;
t_list *ios_conectadas;
pthread_mutex_t mtx_ios;
pthread_t h_planificador_largo_plazo;
pthread_t h_planificador_corto_plazo;

int main(int argc, char *argv[])
{
    saludar("kernel_scheduler");
    inicializar(argv[1], argv[2]); // arma las conexiones, inicializa loggers, config y empieza el 1er proceso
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
            // log_info(logger, "Nueva conexión recibida en socket: %d", socket_cliente);
            aceptar_conexion(socket_cliente);
        }
        
    }
    return 0;
}

void fin_programa(int valor){
    //pthread_mutex_lock(&mtx_ks_activo);
    //ks_activo=false; //para cancelar todos los hilos cerrando los sockets
    //pthread_mutex_unlock(&mtx_ks_activo);
    /*if (queue_algorithms != NULL) {
        string_array_destroy(queue_algorithms); // Macro de las commons para romper char**
    }*/
    if (socket_servidor != -1){
        close(socket_servidor);
        socket_servidor = -1;
    }
    
    pthread_mutex_lock(&mtx_cpus);
    if (cpus_conectadas != NULL){
        list_iterate(cpus_conectadas, cerrar_socket_cpu);    
    } 
    pthread_mutex_unlock(&mtx_cpus);
    
    pthread_mutex_lock(&mtx_ios);
    if (ios_conectadas != NULL){
        list_iterate(ios_conectadas, cerrar_socket_io);
    } 
    pthread_mutex_unlock(&mtx_ios);

    pthread_mutex_lock(&mtx_socket_memoria);
    bool socket_memory_activo = socket_kernel_memory != -1;
    if (socket_memory_activo){
        close(socket_kernel_memory);
        socket_kernel_memory = -1;
    } 
    pthread_mutex_unlock(&mtx_socket_memoria);
    
    


    pthread_cancel(h_planificador_largo_plazo);
    pthread_cancel(h_planificador_corto_plazo);
    pthread_cancel(h_memory);

    pthread_join(h_planificador_largo_plazo, NULL); 
    pthread_join(h_planificador_corto_plazo, NULL);
    pthread_join(h_memory, NULL);

    join_hilos_ios();
    join_hilos_cpus();

    usleep(50000);

    liberar_procesos(fin_por_programa);

    liberar_estructuras();
    


    exit(0);
}
