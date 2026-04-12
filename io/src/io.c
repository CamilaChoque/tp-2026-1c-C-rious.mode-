#include <../include/io.h>

t_config* config;
t_log* logger;
t_log_level log_level;


int main(int argc, char* argv[]) {
    saludar("io");

    obtener_config();
    logger = log_create("io.log", "IO", true, log_level);





    return 0;
}

void obtener_config (){
    config = config_create ("io.config");
    log_level = log_level_from_string (config_get_string_value (config, "LOG_LEVEL"));


}