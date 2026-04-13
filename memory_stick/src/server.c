#include "../include/server.h"

int socket_server_memory_stick;

/**
 * @brief Inicia el servidor de Memory Stick para esperar conexiones de los CPUs
 */
void iniciar_servidor_memory_stick()
{
    socket_server_memory_stick = iniciar_servidor(configuracion->ip, configuracion->puerto);
    log_info(logger, "Servidor Memory Stick iniciado en %s:%s", configuracion->ip, configuracion->puerto);
}

/**
 * @brief Atiende a un CPU conectado
 * @param[in] socket_cpu Puntero al socket del CPU
 */
void atender_cpu(int *socket_cpu)
{
    // TODO implementar
}