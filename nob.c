#define NOB_IMPLEMENTATION
#include "nob.h"

#define APP_NAME "dbus"
#define BUILD_FOLDER "bin"

int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);

    if (!nob_mkdir_if_not_exists(BUILD_FOLDER)) return 1;

    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "cc");
    nob_cmd_append(&cmd, "-Wall", "-Wextra", "-ggdb");
    nob_cmd_append(&cmd, "-I.");
    nob_cmd_append(&cmd, "main.c");
    nob_cmd_append(&cmd, "logger/file.c");

    nob_cmd_append(&cmd, "-o", BUILD_FOLDER"/"APP_NAME);

    if (!nob_cmd_run(&cmd)) return 1;

    return 0;
}
