#ifndef __DBUS_AUTH_H
#define __DBUS_AUTH_H

#include <sys/socket.h>

#include "dbus-common.h"

bool DBUS_auth(DBUS *dbus);
bool DBUS_hello(DBUS *dbus);

#if defined(DBUS_IMPLEMENTATION)
bool DBUS_auth(DBUS *dbus) {
    struct iovec send_iov[] = {
        { .iov_base = "\0", .iov_len = 1 },
        { .iov_base = "AUTH EXTERNAL\r\n", .iov_len = strlen("AUTH EXTERNAL\r\n") },
        { .iov_base = "DATA\r\n", .iov_len = strlen("DATA\r\n") },
        { .iov_base = "NEGOTIATE_UNIX_FD\r\n", .iov_len = strlen("NEGOTIATE_UNIX_FD\r\n") },
        { .iov_base = "BEGIN\r\n", .iov_len = strlen("BEGIN\r\n") }
    };

   struct msghdr send_msg = {
        .msg_iov = send_iov,
        .msg_iovlen = 5
    };

    ssize_t bytes = sendmsg(dbus->fd, &send_msg, MSG_DONTWAIT|MSG_NOSIGNAL);
    if (bytes == -1) {
        fprintf(stderr, "error: failed to send auth payload\n");
        return false;
    }

    if (!DBUS_wait(dbus, 1000 * 24)) {
        fprintf(stderr, "error: timeout to receive auth reply\n");
        return false;
    }

    char buf[512] = {0};
    bytes = DBUS_recvmsg(dbus, buf, 512);
    if (bytes == -1) {
        fprintf(stderr, "error: failed to receive message from auth reply\n");
        return false;
    }

    char *reply = strtok(buf + 6, " ");
    if (strcmp(reply, "OK") != 0) {
        fprintf(stderr, "error: authentication failed: %s\n", strtok(buf, "\r\n"));
        return false;
    }

    return true;
}

bool DBUS_hello(DBUS *dbus) {
    DBUS_Msg msg = {0};
    msg.header.endianness = DBUS_ENDIAN_LITTLE;
    msg.header.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.header.version = DBUS_PROTOCOL_VERSION;
    msg.header.serial = DBUS_get_serial();

    DBUS_Msg_Field fields[] = {
        DBUS_FIELD_PATH("/org/freedesktop/Dbus"),
        DBUS_FIELD_INTERFACE("org.freedesktop.DBus"),
        DBUS_FIELD_DESTINATION("org.freedesktop.DBus"),
        DBUS_FIELD_MEMBER("Hello")
    };

    msg.fields.items = (DBUS_Msg_Field*) &fields;
    msg.fields.count = ARRAY_LEN(fields);
    msg.fields.capacity = msg.fields.count;

    if (!DBUS_msg_send(dbus, msg)) return false;
    if (!DBUS_wait(dbus, 1000 * 24)) return false;

    DBUS_Msg reply = {0};
    if (!DBUS_msg_recv(dbus, &reply)) return false;

    if (reply.header.length == 0) {
        fprintf(stderr, "error: failed to hello\n");
        return false;
    }

    DBUS_Type_Value name = {0};
    name.type = DBUS_TYPE_STRING;
    name.endian = DBUS_ENDIAN_BIG;

    DBUS_parse_type_value(dbus, &name, reply.body);

    dbus->name = (DBUS_String) {
        .data = strdup(name.string),
        .length = name.length
    };
    return true;
}
#endif

#endif
