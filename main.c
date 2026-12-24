#include <stdio.h>
#include <unistd.h>

#define DBUS_IMPLEMENTATION
#include "dbus.h"

int main(void) {
    struct dbus_t dbus = {0};

    if (dbus_init(&dbus, "/run/user/1000/bus") != 0) return 1;

    struct dbus_msg_t msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    if (dbus_serial_next(&dbus, &msg.serial) != 0) return 1;

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Hello");

    if (dbus_send(&dbus, msg) != 0) return 1;

    while (1) {
        struct dbus_msg_t reply = {0};
        if (dbus_receive(&dbus, &reply) != 0) return 1;

        if (reply.fields[DBUS_FIELD_CODE_REPLY_SERIAL].uint32 != msg.serial) {
            printf("Wrong serial\n");
            dbus_message_free(&reply);
            continue;
        }

        struct dbus_value_t name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&name, &reply.body) != 0) return 1;
        printf("Name: %s\n", name.string);

        dbus_value_free(&name);
        dbus_message_free(&reply);
    }

    close(dbus.fd);
    return 0;
}
