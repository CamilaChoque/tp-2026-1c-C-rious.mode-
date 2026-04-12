#include <../include/configuraciones.h>
/**
 * @brief Lee el archivo e inicializa las configraciones.
 */
void obtener_config()
{
    config = config_create("memory_stick.config");
    if (config == NULL)
    {
        printf("No se pudo leer el archivo de configuracion\n");
        exit(1);
    }

    configuraciones = malloc(sizeof(t_configuraciones));
    configuraciones->ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    configuraciones->puerto_kernel_memory = config_get_int_value(config, "PUERTO_KERNEL_MEMORY");
    configuraciones->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuraciones->memory_delay = config_get_int_value(config, "MEMORY_DELAY");
}

/**
 * @brief Inicializa el log.
 */
void iniciar_log()
{
    log_create("memory_stick.log", "MEMORY_STICK", true, configuraciones->log_level);
}