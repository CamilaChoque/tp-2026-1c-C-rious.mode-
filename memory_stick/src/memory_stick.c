#include <../include/memory_stick.h>

int main(int argc, char *argv[])
{
    saludar("memory_stick");
    obtener_config();
    iniciar_log();

    finalizar();
    return 0;
}

void finalizar()
{
    config_destroy(config);
    free(configuraciones);
}
