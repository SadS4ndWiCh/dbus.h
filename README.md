# dbus.h

A minimal DBUS implementation written in C from scratch with ZERO dependencies, 
built as header files only. (not single header file for now).

## features

- Connect and auth to DBUS socket
- Send messages
- Parse replies
- Single sync blocked thread

## minimal example

Initialize:

```c
#define DBUS_IMPLEMENTATION
#include "dbus.h"

DBUS dbus = {0};

if (!DBUS_init(&dbus)) exit(EXIT_FAILURE);
if (!DBUS_auth(&dbus)) exit(EXIT_FAILURE);
if (!DBUS_hello(&dbus)) exit(EXIT_FAILURE);
```

Send message:

```c
DBUS_Msg msg = {0};
msg.header.endianness = DBUS_ENDIAN_LITTLE;
msg.header.type = DBUS_MSG_TYPE_METHOD_CALL;
msg.header.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
msg.header.version = DBUS_PROTOCOL_VERSION;
msg.header.serial = DBUS_get_serial();

DBUS_Msg_Field fields[] = {
    DBUS_FIELD_PATH("/org/mpris/MediaPlayer2"),
    DBUS_FIELD_INTERFACE("org.mpris.MediaPlayer2.Player"),
    DBUS_FIELD_DESTINATION("org.mpris.MediaPlayer2.cmus"),
    DBUS_FIELD_MEMBER("Next"),
    DBUS_FIELD_SENDER(dbus->name.data)
};

msg.fields.items = (DBUS_Msg_Field*) &fields;
msg.fields.count = ARRAY_LEN(fields);
msg.fields.capacity = msg.fields.count;

DBUS_msg_send(dbus, msg);
```

Receive message:

```c
DBUS_Msg reply = {0};
if (!DBUS_msg_recv(dbus, &reply)) exit(EXIT_FAILURE);

uint32_t reply_serial = 0;
for (uint8_t i = 0; i < reply.fields.count; ++i) {
    DBUS_Msg_Field field = reply.fields.items[i];
    if (field.code == DBUS_MSG_FIELD_CODE_REPLY_SERIAL) {
        reply_serial = field.value.uint32;
        break;
    }
}

// Parse based in the serial
// `reply.body` is a byte array of `reply.header.length` length
// Use `DBUS_parse_type_value` to iteratively parse values until reach the end
```

View in the files:

- [main.c](./main.c)
- [mpris.h](./mpris.h)
- [dbus-methods.h](./dbus-methods.h)
