//aca desarrollaremos las funciones para recibir y leer las instrucciones del proceso
#include "procesos.h"
/*hacer una funcion que haga recv para obtener el string y 
número del pid del path serializado, deserializar lo obtenido y retornarlo
*/


//funcion recibir mensaje
//recibir opcode...esta
//chequear si esta bien...esta
//switch con opcode que tenga un case que sea sobre recibir path y pid 0
//
/*
t_buffer respuesta;
respuesta.size = TAMANIO_CONTEXTO_ACORDADO;
respuesta.stream = malloc(respuesta.size);

// 3. Recibimos el payload directo al stream
recv(socket_kernel_scheduler, respuesta.stream, respuesta.size, MSG_WAITALL);
deserializar pid y path
free(respuesta.stream);
*/



t_paquete *paquete_a_deserializar = crear_paquete(recibir_operacion(socket_cliente));
uint32_t size_payload = recibir_uint32(socket_cliente);
paquete_a_deserializar -> buffer = crear_buffer(size_payload);
paquete_a_deserializar -> buffer -> stream = recibir_buffer(size_payload, socket_cliente);
//debo cambiar recibir buffer o implementar una nueva, porque esta haciendo un doble malloc

switch(paquete_a_deserializar->codigo_operacion) {

    case OBTENER_PATH: {
        uint32_t len_path;
        char* path = leer_string_de_buffer(paquete_a_deserializar->buffer, len_path);
        uint32_t pid = leer_uint32_de_buffer(paquete_a_deserializar->buffer);
    break;    
    }

    case OBTENER_CONTEXTO: {


    break;
    }

    case HANDSHAKE_ERROR: {
    
    break;    
    }
    default: 
}

