#include "../include/memory_stick.h"

int main(int argc, char *argv[])
{
    signal(SIGINT, sign_handler);
    saludar("memory_stick");
    // Obtengo config e incializo el log
    obtener_config();
    iniciar_log();

    // Conecto con el kernel memory
    conectar_kernel_memory();

    

    // Finalizo
    finalizar();
    return 0;
}
