#include <../include/memory_stick.h>

int main(int argc, char *argv[])
{
    saludar("memory_stick");
    // Obtener configuraciones
    obtener_config();
    // Creao el log
    iniciar_log();
    // Conecto con el kernel memory
    conectar_kernel_memory();
    // Finalizo
    finalizar();
    return 0;
}
