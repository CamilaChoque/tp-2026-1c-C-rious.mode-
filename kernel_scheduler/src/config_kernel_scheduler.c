#include "../include/config_kernel_scheduler.h"
#include "../include/procesos.h"
#include "../include/conectividad.h"
#include "../include/kernel_memory_handler.h"

void inicializar_mutex();

t_config *config;
t_log *logger;
t_log_level log_level;

char *puerto_kernel_scheduler;
char *ip_kernel_memory;
char *puerto_kernel_memory;
int socket_kernel_memory;
int socket_servidor;
char* planification_algorithm;
char** queue_algorithms;
char* queue_preemption;
int rr_quantum;
int suspension_timeout;
int cpus_liberadas_por_compactacion;
bool hay_corrupcion=false;
//bool ks_activo = true; //para cuando hacemos ctrl c
int cantidad_de_colas = 1;
uint32_t pid_global=0;
t_queue* cola_new;
t_list* l_susp_ready;
t_queue** colas_ready;
t_queue** colas_desalojados_compactacion;
t_queue* cola_desalojados_corrupcion;
t_list* l_block; // no me importa el orden xq la ejecucion con IO sucede en el momento
t_list* l_exec;
t_list* pid_susp_evaluados;
t_list *lista_global_mutex;

pthread_t h_memory;

pthread_mutex_t mtx_new;
pthread_mutex_t mtx_ready;
pthread_mutex_t mtx_susp_ready;
pthread_mutex_t mtx_susp_block;
pthread_mutex_t* mtx_colas_ready; //Tengo que revisar si esto es correcto, pero como no sabes la cantidad de colas que vas a crear, tambien el mtx tiene que ser dinamico para cada una generada (creo).
pthread_mutex_t* mtx_colas_desalojados;
pthread_mutex_t mtx_block;
pthread_mutex_t mtx_exec;
pthread_mutex_t mtx_desalojados;
pthread_mutex_t mtx_desalojados_corrupcion;
pthread_mutex_t mtx_los_evaluados;
pthread_mutex_t mtx_peor_prioridad;
pthread_mutex_t mutex_corrupcion;
//pthread_mutex_t mtx_ks_activo;

pthread_mutex_t mtx_cpus;
pthread_mutex_t mtx_mutex;
pthread_mutex_t mtx_interrupcion;
pthread_mutex_t mtx_pid_nuevo;
pthread_mutex_t mtx_socket_memoria;

sem_t sem_hay_cpus_libre;
sem_t sem_hay_proceso_ready;
sem_t sem_hay_proceso_new;
sem_t sem_hay_proceso_block;
sem_t sem_permitir_planificacion_LP;
sem_t sem_permitir_planificacion_CP;
sem_t sem_proceso_creado;

t_config *obtener_config(char* archivo_config)
{
    config = config_create(archivo_config);

    if (config == NULL)
    {
        printf("CONFIG NULL\n");
        perror("No se pudo cargar el config.");
        exit(EXIT_FAILURE);
    }

    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    planification_algorithm = config_get_string_value(config,"PLANIFICATION_ALGORITHM");
    queue_algorithms = config_get_array_value(config,"QUEUES_ALGORITHMS");
    queue_preemption = config_get_string_value(config,"QUEUE_PREEMPTION");
    rr_quantum = config_get_int_value(config,"RR_QUANTUM");
    suspension_timeout = config_get_int_value(config,"SUSPENSION_TIMEOUT");

    printf("Config cargado correctamente.\n");
    return config;
}

t_log *iniciar_logger(void)
{
    t_log *nuevo_log;

    nuevo_log = log_create("kernel.log", "KERNEL", true, log_level);

    if (nuevo_log == NULL)
    {
        printf("ERROR creando logger.\n");
        exit(EXIT_FAILURE);
    }

    printf("Logger conectado correctamente.\n");

    return nuevo_log;
}

int handshake_kernel_memory(t_log *logger, char *ip, char *puerto_km)
{

    int fd_kernel_memory = crear_conexion(ip, puerto_km);
    if (fd_kernel_memory == -1)
    {
        log_error(logger, "No se pudo conectar con el kernel memory");
        exit(EXIT_FAILURE);
    }

    op_code presentacion = KERNEL_SCHEDULER;
    send(fd_kernel_memory, &presentacion, sizeof(op_code), 0);

    op_code respuesta;
    size_t bytes_recibidos = recv(fd_kernel_memory, &respuesta, sizeof(op_code), MSG_WAITALL);

    // log_debug(logger,"No llega el socket kernel_memory");
    
    if (bytes_recibidos <= 0)
    {
        log_error(logger, "Kernel Memory no respondio o se desconecto.");
        return -1; // Es mejor EXIT FAILURE? buscar luego cual es mejor en este caso.
    }

    if (respuesta == HANDSHAKE_OK)
    {
        log_info(logger, "## Conectado a Kernel Memory");
    return fd_kernel_memory;
    }
    else if (respuesta == HANDSHAKE_ERROR)
    {
        log_error(logger, "Kernel Memory rechazo la conexion.");
        return -1;
    }
    else
    {
        log_error(logger, "Respuesta inesperada en handshake");
        return -1;
    }
}


void inicializar(char* config, char* path_proceso_inicial)
{
    obtener_config(config);
    logger = iniciar_logger();
    if (logger == NULL)
    {
        perror("No se puede crear el logger");
        exit(EXIT_FAILURE);
    }

    cola_new       = queue_create();
    cola_desalojados_corrupcion = queue_create();
    l_susp_ready   = list_create();
    l_block        = list_create();
    l_exec         = list_create();
    cpus_conectadas = list_create();
    ios_conectadas = list_create();
    lista_global_mutex = list_create();
    pid_susp_evaluados = list_create();
    

    if(strcmp(planification_algorithm, "CMN") == 0) //Esto es para que verifique el .config y si es CMN, entonces empiece a crear la cantidad de colas requeridas.
    {
        cantidad_de_colas = 0;
        while(queue_algorithms[cantidad_de_colas]!= NULL)
        {
            cantidad_de_colas ++;
        }
        log_debug(logger, "Modo CMN detectado, instanciando %d niveles de prioridad",cantidad_de_colas);

    }

    //Aca generas las colas_ready segun lo extraido en la variable cantidad_de_colas de .config
    colas_ready = malloc(sizeof(t_queue*) * cantidad_de_colas);
    colas_desalojados_compactacion = malloc(sizeof(t_queue*) * cantidad_de_colas);


    mtx_colas_ready = malloc(sizeof(pthread_mutex_t) * cantidad_de_colas);
    mtx_colas_desalojados = malloc(sizeof(pthread_mutex_t) * cantidad_de_colas);

    int i = 0;
    while (i < cantidad_de_colas)
    {
        colas_ready[i] = queue_create();
        pthread_mutex_init(&mtx_colas_ready[i], NULL);
        
        colas_desalojados_compactacion[i] = queue_create(); // Usarias la lectura del .config para tener el mismo i que crea las colas_multinivel y asi creas las colas_auxiliares de forma espejada.
        pthread_mutex_init(&mtx_colas_desalojados[i], NULL);
        i++;
    }   

    inicializar_mutex();
    inicializar_semaforos();
    log_debug(logger, "Servidor listo para recibir clientes");
    socket_servidor = iniciar_servidor(puerto_kernel_scheduler);
    socket_kernel_memory = handshake_kernel_memory(logger, ip_kernel_memory, puerto_kernel_memory); //aca hace handshake
    
    if (socket_kernel_memory != -1)
    {
        int *socket_kernel_memory_h = malloc(sizeof(int));
        *socket_kernel_memory_h = socket_kernel_memory;
        pthread_create(&h_memory,NULL,atender_memoria,socket_kernel_memory_h);
        // pthread_detach(h_memory);
    }
    else{
        exit(EXIT_FAILURE);
    }

    //t_pcb* proceso_inicial = crear_proceso(0, path_proceso_inicial); 
    crear_proceso(0, path_proceso_inicial); 
    

    /*porque es el primer proceso entonces importa que al inicializar sea una de las primeras 
    operaciones que se haga antes que conectar con IO y CPU. Es el primer ready que nunca 
    mas volvera a aparecer x eso aparte creamos un hilo que este pendiente en pasar a ready nuevos 
    procesos*/ 
}

void inicializar_mutex(){
    // pthread_mutex_init(&mtx_ready, NULL);
    pthread_mutex_init(&mtx_susp_ready, NULL);
    pthread_mutex_init(&mtx_susp_block,NULL);
    pthread_mutex_init(&mtx_cpus, NULL);
    pthread_mutex_init(&mtx_block,NULL);
    pthread_mutex_init(&mtx_exec,NULL);
    pthread_mutex_init(&mtx_new,NULL);
    pthread_mutex_init(&mtx_desalojados,NULL);
    pthread_mutex_init(&mtx_desalojados_corrupcion,NULL);
    pthread_mutex_init(&mtx_interrupcion,NULL);
    pthread_mutex_init(&mtx_mutex, NULL);
    pthread_mutex_init(&mtx_ios, NULL);
    pthread_mutex_init(&mtx_pid_nuevo, NULL);
    pthread_mutex_init(&mtx_socket_memoria, NULL);
    pthread_mutex_init(&mtx_los_evaluados, NULL);
    pthread_mutex_init(&mutex_corrupcion, NULL);
    pthread_mutex_init(&mtx_peor_prioridad, NULL);
    //pthread_mutex_init(&mtx_ks_activo, NULL);
}
void inicializar_semaforos(){
    sem_init(&sem_hay_cpus_libre,      0, 0);
    sem_init(&sem_hay_proceso_ready,  0, 0);
    sem_init(&sem_hay_proceso_new,    0, 0);
    sem_init(&sem_hay_proceso_block,  0, 0);
    sem_init(&sem_permitir_planificacion_LP,0,1);
    sem_init(&sem_permitir_planificacion_CP,0,1);
    sem_init(&sem_proceso_creado, 0, 0);
}

void liberar_semaforos(){
    sem_destroy(&sem_hay_cpus_libre);
    sem_destroy(&sem_hay_proceso_ready);
    sem_destroy(&sem_hay_proceso_new);
    sem_destroy(&sem_hay_proceso_block);
    sem_destroy(&sem_permitir_planificacion_LP);
    sem_destroy(&sem_permitir_planificacion_CP);
    sem_destroy(&sem_proceso_creado);
}
void liberar_mutex(){
    pthread_mutex_destroy(&mtx_susp_ready);
    pthread_mutex_destroy(&mtx_susp_block);
    pthread_mutex_destroy(&mtx_cpus);
    pthread_mutex_destroy(&mtx_block);
    pthread_mutex_destroy(&mtx_exec);
    pthread_mutex_destroy(&mtx_new);
    pthread_mutex_destroy(&mtx_desalojados);
    pthread_mutex_destroy(&mtx_desalojados_corrupcion);
    pthread_mutex_destroy(&mtx_interrupcion);
    pthread_mutex_destroy(&mtx_mutex);
    pthread_mutex_destroy(&mtx_ios);
    pthread_mutex_destroy(&mtx_pid_nuevo);
    pthread_mutex_destroy(&mtx_socket_memoria);
    pthread_mutex_destroy(&mtx_los_evaluados);
    pthread_mutex_destroy(&mtx_peor_prioridad);
    
}

void liberar_configuraciones(){
    if (strcmp(planification_algorithm, "CMN") == 0 && queue_algorithms != NULL) {
        string_array_destroy(queue_algorithms); 
    }
    
    if (config != NULL) {
        config_destroy(config);
    }
    
    if (logger != NULL) {
        log_destroy(logger);
    }
}

void liberar_estructuras(){
    queue_destroy(cola_new);
    queue_destroy(cola_desalojados_corrupcion);
    list_destroy(l_susp_ready);
    list_destroy(l_block);
    list_destroy(l_exec);
    
    if(lista_global_mutex != NULL){
    pthread_mutex_lock(&mtx_mutex);
    list_destroy_and_destroy_elements(lista_global_mutex, destruir_mutex_particular);
    pthread_mutex_unlock(&mtx_mutex);
    }

    if(cpus_conectadas != NULL){
    pthread_mutex_lock(&mtx_cpus);
    list_destroy_and_destroy_elements(cpus_conectadas, destruir_cpu_particular);
    pthread_mutex_unlock(&mtx_cpus);
    }

    if(ios_conectadas != NULL){
    pthread_mutex_lock(&mtx_ios);
    list_destroy_and_destroy_elements(ios_conectadas, destruir_io_particular);
    pthread_mutex_unlock(&mtx_ios);
    }


    free(colas_ready);
    free(colas_desalojados_compactacion);
    free(mtx_colas_ready);
    free(mtx_colas_desalojados);

    liberar_mutex();
    liberar_semaforos();
    liberar_configuraciones();
    
    if (pid_susp_evaluados != NULL) {
        list_destroy(pid_susp_evaluados);
    }
}

//operaciones necesarias para liberar

void destruir_mutex_particular(void *arg){
    t_mutex *mtx = (t_mutex *)arg;
    if (mtx != NULL) {
        free(mtx->nombre);         
        queue_destroy(mtx->bloqueados); 
        free(mtx);                 
    }
}

void destruir_cpu_particular(void *arg){
    t_cpu *cpu = (t_cpu *)arg;
    // pthread_mutex_lock(&cpu->mtx_cpu);
    if (cpu != NULL) {
    // cpu->proceso_actual = NULL;
        pthread_mutex_destroy(&cpu->mtx_cpu);
        free(cpu);
    }
    // pthread_mutex_unlock(&cpu->mtx_cpu);
}

void destruir_io_particular(void *arg){
    t_io *io = (t_io *)arg;
    if (io != NULL) {
        free(io);
    }
}