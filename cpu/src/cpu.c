#include <../include/cpu.h>

typedef struct {
    int socket;
    char* ip;
    int puerto;} t_memory_stick;
   




int socket_kernel_scheduler;
int socket_kernel_memory;
t_list* lista_memory_sticks;
sem_t sem_lista_memory_sticks;
t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_scheduler;
int puerto_kernel_scheduler;
char* ip_kernel_memory;
int puerto_kernel_memory;



int main(int argc, char* argv[]) {
    saludar("cpu");
    ObtenerConfig();



    logger= log_create("cpu.log", "CPU",true,log_level);

    if (logger == NULL)
    {
        perror("No se pudo loggear\n");
        exit(1);
    }

    log_info(logger, "Logger iniciado");

    conectar_kernel_scheduler();
    conectar_kernel_memory();
    lista_memory_sticks = list_create();
    sem_init(&sem_lista_memory_sticks, 0, 1);



    log_info(logger, "CPU lista");
    return 0;
}




    //conexion al kernel scheduler
    void conectar_kernel_scheduler(){
        socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
        if (socket_kernel_scheduler == -1){
            log_error(logger, "No se pudo conectar al Kernel Scheduler");
            exit(1);
        }
        log_info(logger, "Conectado a Kernel Scheduler");

        op_code saludo = CPU; 
        send(socket_kernel_scheduler, &saludo, sizeof(op_code), 0);

        op_code respuesta;
        respuesta = recibir_operacion(socket_kernel_scheduler);
        if (respuesta == HANDSHAKE_ERROR) 
        {
            log_error(logger, "Error en handshake con Kernel Scheduler");
            exit(1); 
        }
        log_info(logger, "Handshake exitoso con Kernel Scheduler");

    }
    
    //conexion al kernel memory
    void conectar_kernel_memory(){
        socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
        if (socket_kernel_memory == -1)
        {
            log_error(logger, "No se pudo conectar al Kernel Memory");
            exit(1);
        }
        log_info(logger, "Conectado a Kernel Memory");

        op_code saludo = CPU; 
        send(socket_kernel_memory, &saludo, sizeof(op_code), 0);

        op_code respuesta;
        respuesta = recibir_operacion(socket_kernel_memory);
        if (respuesta == HANDSHAKE_ERROR) 
        {
            log_error(logger, "Error en handshake con Kernel Memory");
            exit(1); 
        }
        log_info(logger, "Handshake exitoso con Kernel Memory");
    }


    //memory sticks

    void conectar_memory_stick(char* ip, int puerto){
        pthread_t identificador_hilo_ms; 
        t_memory_stick* memory_stick = malloc(sizeof(t_memory_stick));
        memory_stick->ip = ip;
        memory_stick->puerto = puerto;
        pthread_create(&identificador_hilo_ms, NULL, hilo_de_conexiones_memory_stick, memory_stick); 
        pthread_detach(identificador_hilo_ms);}

    
    void* hilo_de_conexiones_memory_stick(void* argumento){
        t_memory_stick* memory_stick = (t_memory_stick*) argumento;
        memory_stick->socket = crear_conexion(memory_stick->ip, memory_stick->puerto);
        if (memory_stick->socket == -1){
            log_error(logger, "Error al conectar a Memory Stick");
            free(memory_stick->ip);  
            free(memory_stick); 
            return NULL; }

        log_info(logger, "Conectado a Memory Stick %s:%d", memory_stick->ip, memory_stick->puerto);

        //ahora creo el handshake

        op_code codigo = CPU; 
        send(memory_stick->socket, &codigo, sizeof(op_code), 0);
        op_code respuesta;
        ssize_t bytes = recv(memory_stick->socket, &respuesta, sizeof(op_code), MSG_WAITALL);
        if (bytes <= 0){
            log_error(logger, "Error recibiendo handshake");
            close(memory_stick->socket);  
            free(memory_stick->ip);
            free(memory_stick);
            return NULL;}
        if (respuesta != HANDSHAKE_OK){
            log_error(logger, "Handshake rechazado");
            close(memory_stick->socket); 
            free(memory_stick);
            return NULL;}
        log_info(logger, "Handshake OK con Memory Stick");


        //elegi usar semaforo ya que me parecio mas facil de entender que el mutex, (igual ver de entender mutex ya que tambien es una opcion)

        sem_wait(&sem_lista_memory_sticks);  //aqui bloqueo para que otro hilo no use la lista (asi evito problemas ya que los hilos comparten recursos),
        list_add(lista_memory_sticks, memory_stick); //aqui agrego mi puntero memory_stick a la lista (no va a copiar mi estructura, solo guarda la direccion)
        sem_post(&sem_lista_memory_sticks); //aqui quito el bloqueo para que lo puedan utilizar (visto en la parte de hilos de SO)

        while (1){
            op_code operacion = recibir_operacion(memory_stick->socket); 
            if (operacion == HANDSHAKE_ERROR){
                log_info(logger, "Memory Stick desconectado");
                sem_wait(&sem_lista_memory_sticks);
                list_remove_element(lista_memory_sticks, memory_stick);
                sem_post(&sem_lista_memory_sticks);
                close(memory_stick->socket); 
                free(memory_stick);
                return NULL;}}

    }



void ObtenerConfig(){
    config = config_create("cpu.config");
    if (config == NULL){
        printf("No se pudo leer el archivo de configuración\n"); 
        exit(1);
    }
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_int_value(config, "PUERTO_KERNEL_SCHEDULER");
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_int_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));

}




    
    








