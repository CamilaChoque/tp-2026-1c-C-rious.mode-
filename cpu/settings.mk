# Libraries
LIBS=utils commons pthread readline m

# Custom libraries' paths
SHARED_LIBPATHS=
STATIC_LIBPATHS=../utils

# Compiler flags
CDEBUG=-g -Wall -DDEBUG -fdiagnostics-color=always
CRELEASE=-O3 -Wall -DNDEBUG

# Source files (*.c) to be excluded from tests compilation
TEST_EXCLUDE=src/main.c

# Default valgrind cpu args:
VALGRIND_ARGS = cpu.config 1

# Valgrind and helgrind flags:
VALGRIND_FLAGS = --leak-check=full --track-origins=yes --show-leak-kinds=all
HELGRIND_FLAGS = --tool=helgrind
