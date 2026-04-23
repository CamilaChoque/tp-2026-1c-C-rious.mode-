#ifndef PROTOCOLO_H
#define PROTOCOLO_H


/*------DEFINICION DE PROTOCOLOS-------*/
typedef enum {
/*-------HANDSHAKE-------*/
HANDSHAKE_OK = 0,
HANDSHAKE_ERROR = -1,
/*------DEFINICION DE MODULO */
KERNEL_MEMORY = 1000,
KERNEL_SCHEDULER = 2000,
CPU = 3000,
IO = 4000,
MEMORY_STICK = 5000,
SWAP = 6000,
CREAR_PROCESO = 7000
}op_code;

typedef enum{
    NEW,
    READY,
    EXECUTE,
    BLOCK,
    SUSP_BLOCK,
    SUSP_READY,
    EXIT
}estados_t;


#endif