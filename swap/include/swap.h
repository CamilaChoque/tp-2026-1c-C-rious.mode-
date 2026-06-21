#ifndef SWAP_H
#define SWAP_H

#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include <fcntl.h> //para macros O_RDWR, O_CREAT
#include <sys/mman.h> //para mmap, munmap, msync, PROT_*, MAP_*
#include <sys/stat.h> //para permisos S_IRUSR, S_IWUSR
#include <unistd.h> // para ftruncate, close

void obtener_config(char *config_path);
t_log* iniciar_log();
int chequeo_respuesta_recv(ssize_t bytes_recibidos);
int handshake_con_kernel_memory(int socket_kernel_memory);
int conectar_con_km_handshake(char* ip_kernel_memory, char* puerto_kernel_memory);
void inicializar_archivo();
void atender_operaciones();
void escritura_swap_handler(t_buffer *buffer_escritura_swap);
void lectura_swap_handler(t_buffer *buffer_lectura_swap);

#endif
