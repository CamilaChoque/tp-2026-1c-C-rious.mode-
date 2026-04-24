#ifndef PROTOCOLO_H
#define PROTOCOLO_H

/*------DEFINICION DE PROTOCOLOS-------*/
typedef enum
{
    /*-------HANDSHAKE-------*/
    HANDSHAKE_OK = 0,
    HANDSHAKE_ERROR = -1,
    /*------DEFINICION DE MODULO */
    KERNEL_MEMORY = 1000,
    OBTENER_PATH = 1002,
    OBTENER_CONTEXTO = 1003,
    KERNEL_SCHEDULER = 2000,
    /*------PROTOCOLO CPU */
    CPU = 3000,
    EJECUTAR_PROCESO = 3001,
    INTERRUPCION = 3002,
    PLUG = 3003,
    IO = 4000,
    MEMORY_STICK = 5000,
    SWAP = 6000
} op_code;

#endif