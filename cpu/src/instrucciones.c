#include "../include/instrucciones.h"

/**
 * @brief Inicializa el diccionario de instrucciones
 */
void inicializar_diccionario_instrucciones()
{
    g_diccionario_instrucciones = dictionary_create();

    static t_instruccion cod_noop = NOOP;
    static t_instruccion cod_set = SET;
    static t_instruccion cod_mov_in = MOV_IN;
    static t_instruccion cod_mov_out = MOV_OUT;
    static t_instruccion cod_sum = SUM;
    static t_instruccion cod_sub = SUB;
    static t_instruccion cod_jnz = JNZ;
    static t_instruccion cod_copy_mem = COPY_MEM;
    static t_instruccion cod_mutex_create = I_MUTEX_CREATE;
    static t_instruccion cod_mutex_lock = I_MUTEX_LOCK;
    static t_instruccion cod_mutex_unlock = I_MUTEX_UNLOCK;
    static t_instruccion cod_mem_alloc = I_MEM_ALLOC;
    static t_instruccion cod_mem_free = I_MEM_FREE;
    static t_instruccion cod_sleep = SLEEP;
    static t_instruccion cod_stdout = STDOUT;
    static t_instruccion cod_stdin = STDIN;
    static t_instruccion cod_init_proc = INIT_PROC;
    static t_instruccion cod_exit = I_EXIT;

    dictionary_put(g_diccionario_instrucciones, "NOOP", &cod_noop);
    dictionary_put(g_diccionario_instrucciones, "SET", &cod_set);
    dictionary_put(g_diccionario_instrucciones, "MOV_IN", &cod_mov_in);
    dictionary_put(g_diccionario_instrucciones, "MOV_OUT", &cod_mov_out);
    dictionary_put(g_diccionario_instrucciones, "SUM", &cod_sum);
    dictionary_put(g_diccionario_instrucciones, "SUB", &cod_sub);
    dictionary_put(g_diccionario_instrucciones, "JNZ", &cod_jnz);
    dictionary_put(g_diccionario_instrucciones, "COPY_MEM", &cod_copy_mem);
    dictionary_put(g_diccionario_instrucciones, "MUTEX_CREATE", &cod_mutex_create);
    dictionary_put(g_diccionario_instrucciones, "MUTEX_LOCK", &cod_mutex_lock);
    dictionary_put(g_diccionario_instrucciones, "MUTEX_UNLOCK", &cod_mutex_unlock);
    dictionary_put(g_diccionario_instrucciones, "MEM_ALLOC", &cod_mem_alloc);
    dictionary_put(g_diccionario_instrucciones, "MEM_FREE", &cod_mem_free);
    dictionary_put(g_diccionario_instrucciones, "SLEEP", &cod_sleep);
    dictionary_put(g_diccionario_instrucciones, "STDOUT", &cod_stdout);
    dictionary_put(g_diccionario_instrucciones, "STDIN", &cod_stdin);
    dictionary_put(g_diccionario_instrucciones, "INIT_PROC", &cod_init_proc);
    dictionary_put(g_diccionario_instrucciones, "EXIT", &cod_exit);
}

/**
 * @brief Obtiene un codigo de instruccion desde un string
 * @param instruccion_string: string de la instruccion
 * @return codigo de instruccion decodificado
 */
t_instruccion obtener_instruccion_desde_string(char *instruccion_string)
{
    string_to_upper(instruccion_string);

    t_instruccion *cod_instruccion = dictionary_get(g_diccionario_instrucciones, instruccion_string);

    if (cod_instruccion == NULL)
    {
        return INVALID;
    }

    return *cod_instruccion;
}

/**
 * @brief Instruccion NOOP
 * @note Representa la instrucción No Operation, es decir, va a consumir solamente el tiempo del ciclo de instrucción.
 */
t_paquete *ejecutar_noop()
{
    // NOOP
    (g_registros_cpu->pc)++;
    return NULL;
}

/**
 * @brief Instruccion SET
 * @param registro registro a asignar
 * @param valor valor que se va a asignar al registro
 * @note Asigna al registro el valor pasado como parámetro.
 */
t_paquete *ejecutar_set(char *registro, char *valor)
{
    bool modifica_pc = false;
    switch (obtener_cod_registros_desde_string(registro))
    {
    case PC:
        g_registros_cpu->pc = atoi(valor);
        modifica_pc = true;
        break;
    case AX:
        g_registros_cpu->AX = atoi(valor);
        break;
    case BX:
        g_registros_cpu->BX = atoi(valor);
        break;
    case CX:
        g_registros_cpu->CX = atoi(valor);
        break;
    case DX:
        g_registros_cpu->DX = atoi(valor);
        break;
    case EAX:
        g_registros_cpu->EAX = atoi(valor);
        break;
    case EBX:
        g_registros_cpu->EBX = atoi(valor);
        break;
    case ECX:
        g_registros_cpu->ECX = atoi(valor);
        break;
    case EDX:
        g_registros_cpu->EDX = atoi(valor);
        break;
    case SI:
        g_registros_cpu->SI = atoi(valor);
        break;
    case DI:
        g_registros_cpu->DI = atoi(valor);
        break;
    default:
        log_error(logger, "No se puede asignar el registro %s o es inválido", registro);
        break;
    }

    if (!modifica_pc)
    {
        (g_registros_cpu->pc)++;
    }
    return NULL;
}

/**
 * @brief Instruccion MOV_IN
 * @param registro_datos registro donde asignar el valor
 * @note Lee el valor de memoria correspondiente a la Dirección Lógica que se encuentra en el Registro SI y lo almacena en el Registro Datos.
 */
t_paquete *ejecutar_mov_in(char *registro_datos)
{
    t_cod_registro cod_reg = obtener_cod_registros_desde_string(registro_datos);
    size_t tam_a_leer = obtener_size_de_registro(cod_reg);
    uint32_t dir_logica = g_registros_cpu->SI; // Dirección lógica origen 

    // 1. Pasar por la MMU pasándole el tamaño para validar SEG_FAULT 
    // mmu_traducir internamente debería llamar a dividir_solicitudes_a_sticks y guardar la lista si todo está OK
    int resultado_traduccion = mmu_traducir(dir_logica, tam_a_leer);
    
    if (resultado_traduccion == -1) 
    {
        // Segmentation Fault.
        t_paquete *paquete_seg_fault = crear_paquete(SEGMENTATION_FAULT);
        paquete_seg_fault->buffer = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(paquete_seg_fault->buffer, g_pid_en_ejecucion);
        return paquete_seg_fault;
    }

    // 2. Alocar el buffer temporal donde los hilos asincrónicos van a consolidar la lectura
    void *buffer_lectura = calloc(1, tam_a_leer);

    // 3. Obtener la lista de sub-peticiones generada durante la traducción
    uint32_t num_segmento = dir_logica / g_tam_max_segmento;
    uint32_t desplazamiento = dir_logica % g_tam_max_segmento;
    t_list *sub_peticiones = dividir_solicitudes_a_sticks(tam_a_leer, num_segmento, desplazamiento);

    // 4. Lanzar la ráfaga de hilos paralelos y esperar que terminen todos con pthread_join
    enviar_solicitudes_a_sticks(sub_peticiones, MMU_LEER, buffer_lectura);

    // 5. Mapear el buffer crudo al tamaño del registro
    uint32_t valor_consolidado = 0;
    memcpy(&valor_consolidado, buffer_lectura, tam_a_leer);
    
    char *valor_str = string_itoa((int)valor_consolidado);
    ejecutar_set(registro_datos, valor_str);
    free(valor_str);
    free(buffer_lectura);

    // LOG Obligatorio de la CPU
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "PID: %d - Acción: LEER - Dirección Física: %d - Valor: %u", 
             g_pid_en_ejecucion, resultado_traduccion, valor_consolidado);
    pthread_mutex_unlock(&g_mx_logg);

    (g_registros_cpu->pc)++;
    return NULL;
}

/**
 * @brief Instruccion MOV_OUT
 * @param registro registro desde donde guardar el valor en memoria
 * @note Lee el valor del Registro Datos y lo escribe en la dirección física de memoria obtenida a partir de la Dirección Lógica almacenada en el Registro DI.
 */
t_paquete *ejecutar_mov_out(char *registro_datos)
{
    t_cod_registro cod_reg = obtener_cod_registros_desde_string(registro_datos);
    size_t tam_a_escribir = obtener_size_de_registro(cod_reg);
    uint32_t valor_a_escribir = (uint32_t)obtener_valor_de_registro(cod_reg);
    uint32_t dir_logica = g_registros_cpu->DI; // Dirección lógica destino 

    // 1. Validar límites del segmento y obtener dirección física base mediante la MMU 
    int resultado_traduccion = mmu_traducir(dir_logica, tam_a_escribir);
    
    if (resultado_traduccion == -1) 
    {
        // SEG FAULT detectado 
        t_paquete *paquete_seg_fault = crear_paquete(SEGMENTATION_FAULT);
        paquete_seg_fault->buffer = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(paquete_seg_fault->buffer, g_pid_en_ejecucion);
        return paquete_seg_fault;
    }

    // 2. Preparar las sub-peticiones de fraccionamiento para los hilos
    uint32_t num_segmento = dir_logica / g_tam_max_segmento;
    uint32_t desplazamiento = dir_logica % g_tam_max_segmento;
    t_list *sub_peticiones = dividir_solicitudes_a_sticks(tam_a_escribir, num_segmento, desplazamiento);

    // 3. Mandar la ráfaga de hilos de escritura pasándole la dirección de la variable local como buffer de origen
    enviar_solicitudes_a_sticks(sub_peticiones, MMU_ESCRIBIR, &valor_a_escribir);

    // LOG Obligatorio de la CPU
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %u", 
             g_pid_en_ejecucion, resultado_traduccion, valor_a_escribir);
    pthread_mutex_unlock(&g_mx_logg);

    (g_registros_cpu->pc)++;
    return NULL;
}

/**
 * @brief Instruccion SUM
 * @param registro_destino registro donde se almacena la suma
 * @param registro_origen registro de suma
 * @note Suma al Registro Destino el Registro Origen y deja el resultado en el Registro Destino.
 */
t_paquete *ejecutar_sum(char *registro_destino, char *registro_origen)
{
    int valor_destino = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_destino));
    int valor_origen = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_origen));
    valor_destino += valor_origen;
    char *valor_str = string_itoa(valor_destino);
    ejecutar_set(registro_destino, valor_str);
    free(valor_str);
    (g_registros_cpu->pc)++;
    return NULL;
}

/**
 * @brief Instruccion SUB
 * @param registro_destino registro donde se almacena la resta
 * @param registro_origen registro de resta
 * @note Resta al Registro Destino el Registro Origen y deja el resultado en el Registro Destino.
 */
t_paquete *ejecutar_sub(char *registro_destino, char *registro_origen)
{
    int valor_destino = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_destino));
    int valor_origen = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro_origen));
    valor_destino -= valor_origen;
    char *valor_str = string_itoa(valor_destino);
    ejecutar_set(registro_destino, valor_str);
    free(valor_str);
    (g_registros_cpu->pc)++;
    return NULL;
}

/**
 * @brief Instruccion JNZ
 * @param registro registro a comprobar
 * @param nuevo_pc nuevo program counter a asignar
 * @note Si el valor del registro es distinto de cero, actualiza el program counter al número de instrucción pasada por parámetro.
 */
t_paquete *ejecutar_jnz(char *registro, char *nuevo_pc)
{
    int pc = atoi(nuevo_pc);
    int valor = obtener_valor_de_registro(obtener_cod_registros_desde_string(registro));
    if (valor != 0)
    {
        g_registros_cpu->pc = pc;
    }
    return NULL;
}

/**
 * @brief Instruccion COPY_MEM
 * @param registro_size cantidad de bytes a copiar
 * @note Toma la dirección apuntada por el registro SI y copia la cantidad de bytes indicadas en el registro tamaño a la posición de memoria apuntada por el registro DI.
 */
t_paquete *ejecutar_copy_mem(char *registro_size)
{
    t_cod_registro reg_size_cod = obtener_cod_registros_desde_string(registro_size);
    uint32_t bytes_a_copiar = obtener_valor_de_registro(reg_size_cod);
    
    uint32_t dir_logica_origen = g_registros_cpu->SI;
    uint32_t dir_logica_destino = g_registros_cpu->DI;

    // --- 1. ETAPA LECTURA (Origen) ---
    int df_origen = mmu_traducir(dir_logica_origen, bytes_a_copiar);
    if (df_origen == -1) {
        t_paquete *paquete_seg_fault = crear_paquete(SEGMENTATION_FAULT);
        paquete_seg_fault->buffer = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(paquete_seg_fault->buffer, g_pid_en_ejecucion);
        return paquete_seg_fault;
    }

    void *buffer_intermedio = calloc(1, bytes_a_copiar);
    uint32_t num_seg_orig = dir_logica_origen / g_tam_max_segmento;
    uint32_t desp_orig = dir_logica_origen % g_tam_max_segmento;
    t_list *subs_leer = dividir_solicitudes_a_sticks(bytes_a_copiar, num_seg_orig, desp_orig);
    
    enviar_solicitudes_a_sticks(subs_leer, MMU_LEER, buffer_intermedio);

    // --- 2. ETAPA ESCRITURA (Destino) ---
    int df_destino = mmu_traducir(dir_logica_destino, bytes_a_copiar);
    if (df_destino == -1) {
        free(buffer_intermedio);
        t_paquete *paquete_seg_fault = crear_paquete(SEGMENTATION_FAULT);
        paquete_seg_fault->buffer = crear_buffer(sizeof(uint32_t));
        agregar_uint32_a_buffer(paquete_seg_fault->buffer, g_pid_en_ejecucion);
        return paquete_seg_fault;
    }

    uint32_t num_seg_dest = dir_logica_destino / g_tam_max_segmento;
    uint32_t desp_dest = dir_logica_destino % g_tam_max_segmento;
    t_list *subs_escribir = dividir_solicitudes_a_sticks(bytes_a_copiar, num_seg_dest, desp_dest);
    
    enviar_solicitudes_a_sticks(subs_escribir, MMU_ESCRIBIR, buffer_intermedio);

    free(buffer_intermedio);
    (g_registros_cpu->pc)++;

    // LOG Obligatorio
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "PID: %d - Acción: COPY_MEM - DF Origen: %d - DF Destino: %d - Tamaño: %u", 
             g_pid_en_ejecucion, df_origen, df_destino, bytes_a_copiar);
    pthread_mutex_unlock(&g_mx_logg);

    return NULL;
}
