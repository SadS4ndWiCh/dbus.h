# dbus.h

A minimal, header-only D-Bus implementation written from scratch in C with ZERO dependencies.

> This is a toy project, so it doesn't handle every edge case yet.

## features

- Connect to a D-Bus socket
- Marshal and unmarshal D-Bus messages
- Send and receive messages
- Wait for replies in a thread-safe manner
- Dispatch incoming signals through the event loop
- Handle received method calls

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
        if (dbus_init(&dbus, "/run/user/1000/bus") != DBUS_STATUS_OK) break;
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

## send message

```c
struct dbus_msg msg = {0};
msg.endian = DBUS_ENDIAN_LITTLE;
msg.type = DBUS_MSG_TYPE_METHOD_CALL;
msg.flags = 0;
msg.version = DBUS_PROTOCOL_VERSION;
dbus_serial_next(&dbus, &msg.serial);

msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("ListNames");
msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus.name);

if (dbus_send(&dbus, msg, NULL) != DBUS_STATUS_OK) {
    // handle error...
}
```

## include arguments in message

Arguments are included by pushing into `body` field in `struct dbus_msg`.

```c
struct dbus_msg msg = {0};
// setting message fields

da_push(msg.body, DBUS_VALUE_STRING("data"));
da_push(msg.body, DBUS_VALUE_UINT32(12));
```

## wait reply

Waiting reply timeout after 1 second by default. Set `DBUS_WAIT_REPLY_TIMEOUT_NS` 
constant before include header with desired timeout in nano seconds.

```c
// message definition...

struct dbus_msg reply = {0};
if (dbus_send(&dbus, msg, &reply) != DBUS_STATUS_OK) return;

// handle reply...
```

## signals

Subscribe to signals:

```c
struct dbus_signal signal = {
    .sender = ":1.064323",
    .interface = "org.freedesktop.DBus.Properties",
    .member = "PropertiesChanged",
    .handler = on_property_changed,
    .data = user_data
};

if (dbus_call_signal_add(dbus, signal) != DBUS_STATUS_OK) {
    // handle error...
}
```

It uses AddMatch to match the signal by `sender`, `interface` and `member`. The 
received signal is handled with function in `signal.handler()`.

Unsubscribe with:

```c
int dbus_call_signal_remove(struct dbus *dbus, struct dbus_signal signal);
```

## methods

Act as a client setting up methods with:

```c
struct dbus_method method = {
    .interface = "org.music.Sample",
    .member = "Example",
    .handler = client_method_example,
    .data = user_data
};

if (dbus_client_method_add(dbus, method) != DBUS_STATUS_OK) {
    // handle error...
}
```

Received message with type `METHOD_CALL` will search if a method with sabe interface 
and member exists, then calls the `method.handler()`.

Remove the method with:

```c
int dbus_client_method_remove(struct dbus *dbus, struct dbus_method new_method);
```
