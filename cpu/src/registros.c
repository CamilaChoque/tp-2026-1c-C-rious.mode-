#include "../include/registros.h"

extern t_dictionary *g_diccionario_registros;
extern t_registros *g_registros_cpu;

/**
 * @brief Inicializa el diccionario de registros con sus códigos
 */
void inicializar_diccionario_registros()
{
    g_diccionario_registros = dictionary_create();
    static t_cod_registro registro_PC = PC;
    static t_cod_registro registro_AX = AX;
    static t_cod_registro registro_BX = BX;
    static t_cod_registro registro_CX = CX;
    static t_cod_registro registro_DX = DX;
    static t_cod_registro registro_EAX = EAX;
    static t_cod_registro registro_EBX = EBX;
    static t_cod_registro registro_ECX = ECX;
    static t_cod_registro registro_EDX = EDX;
    static t_cod_registro registro_SI = SI;
    static t_cod_registro registro_DI = DI;
    dictionary_put(g_diccionario_registros, "PC", &registro_PC);
    dictionary_put(g_diccionario_registros, "AX", &registro_AX);
    dictionary_put(g_diccionario_registros, "BX", &registro_BX);
    dictionary_put(g_diccionario_registros, "CX", &registro_CX);
    dictionary_put(g_diccionario_registros, "DX", &registro_DX);
    dictionary_put(g_diccionario_registros, "EAX", &registro_EAX);
    dictionary_put(g_diccionario_registros, "EBX", &registro_EBX);
    dictionary_put(g_diccionario_registros, "ECX", &registro_ECX);
    dictionary_put(g_diccionario_registros, "EDX", &registro_EDX);
    dictionary_put(g_diccionario_registros, "SI", &registro_SI);
    dictionary_put(g_diccionario_registros, "DI", &registro_DI);
};

/**
 * @brief Obtiene codigo de registro a partir de un string
 * @param[in] registro_string String desde donde se obtiene el registro
 * @warning Se asume que el string siempre es un registro valido
 */
t_cod_registro obtener_cod_registros_desde_string(char *registro_string)
{
    string_to_upper(registro_string);

    t_cod_registro *registro = dictionary_get(g_diccionario_registros, registro_string);

    return *registro;
};

/**
 * @brief Obtiene el contenido del registro
 * @param registro registro del cual se quiere obtener el valor
 * @return valor almacenado en el registro
 */
int obtener_valor_de_registro(t_cod_registro registro)
{
    int valor = 0;
    switch (registro)
    {
    case PC:
        valor = g_registros_cpu->pc;
        break;
    case AX:
        valor = g_registros_cpu->AX;
        break;
    case BX:
        valor = g_registros_cpu->BX;
        break;
    case CX:
        valor = g_registros_cpu->CX;
        break;
    case DX:
        valor = g_registros_cpu->DX;
        break;
    case EAX:
        valor = g_registros_cpu->EAX;
        break;
    case EBX:
        valor = g_registros_cpu->EBX;
        break;
    case ECX:
        valor = g_registros_cpu->ECX;
        break;
    case EDX:
        valor = g_registros_cpu->EDX;
        break;
    case SI:
        valor = g_registros_cpu->SI;
        break;
    case DI:
        valor = g_registros_cpu->DI;
        break;
    }

    return valor;
}

/**
 * @brief Devuelve el tamaño del registro
 * @param registro registro del cual se quiere obtener el valor
 * @return Tamaño del registro
 */
size_t obtener_size_de_registro(t_cod_registro registro)
{
    size_t size = 0;
    switch (registro)
    {
    case PC:
        size = sizeof(g_registros_cpu->pc);
        break;
    case AX:
        size = sizeof(g_registros_cpu->AX);
        break;
    case BX:
        size = sizeof(g_registros_cpu->BX);
        break;
    case CX:
        size = sizeof(g_registros_cpu->CX);
        break;
    case DX:
        size = sizeof(g_registros_cpu->DX);
        break;
    case EAX:
        size = sizeof(g_registros_cpu->EAX);
        break;
    case EBX:
        size = sizeof(g_registros_cpu->EBX);
        break;
    case ECX:
        size = sizeof(g_registros_cpu->ECX);
        break;
    case EDX:
        size = sizeof(g_registros_cpu->EDX);
        break;
    case SI:
        size = sizeof(g_registros_cpu->SI);
        break;
    case DI:
        size = sizeof(g_registros_cpu->DI);
        break;
    }

    return size;
}