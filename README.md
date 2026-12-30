# dbus.h

A minimal, header-only D-Bus implementation written from scratch in C with ZERO dependencies.

> This is a toy project, so it doesn't handle every edge case yet.

## features

- Connect to a D-Bus socket
- Marshal and unmarshal D-Bus messages
- Send and receive messages
- Wait for replies in a thread-safe manner
- Dispatch incoming signals through the event loop

## usage

Copy `dbus.h` into your project and define `DBUS_IMPLEMENTATION` before including 
it in exactly one source file.

```c
#define DBUS_IMPLEMENTATION
#include "dbus.h"
```

In all other source files, simply include `dbus.h`.

## minimal example

```c
#include <signal.h>

#define DBUS_IMPLEMENTATION
#include "dbus.h"

volatile sig_atomic_t g_running = 1;

void signal_handler(int sig) {
    (void) sig;
    g_running = 0;
}

int main(void) {
    signal(SIGINT, signal_handler);

    struct dbus dbus = {0};
    pthread_t worker = {0};

    do {
        if (dbus_init(&dbus, "/run/user/1000/bus") != 0) break;
        if (pthread_create(&worker, NULL, dbus_worker, &dbus) != 0) break;
        if (dbus_call_hello(&dbus) != 0) break;

        while (g_running) {
            dbus_handle_ready_signals(&dbus);
            sleep(1);
        }
    } while (0);

    if (pthread_cancel(worker) != 0) return 1;
    if (pthread_join(worker, NULL) != 0) return 1;

    close(dbus.fd);
    return 0;
}
```
> Check the `main.c` file to view an example to get music metadata with `mpris.h`

Compile and run:

```sh
$ cc -o nob nob.c
$ ./nob
$ ./bin/dbus
```

> The session bus socket path may vary depending on your system and user ID.
