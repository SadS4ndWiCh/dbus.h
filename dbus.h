#ifndef __DBUS_H
#define __DBUS_H

#include "dbus-common.h"
#include "dbus-methods.h"

#if defined(DBUS_IMPLEMENTATION)
#include <poll.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <endian.h>
#include <unistd.h>
#include <sys/un.h>
#include <sys/socket.h>
#include <netinet/in.h>

const char *DBUS_SOCKET_ENV = "DBUS_SESSION_BUS_ADDRESS";
const char *DBUS_SOCKET_PATH_PREFIX = "unix:path=";

// General
bool DBUS_init(DBUS *dbus) {
    if (!DBUS_arena_init(&dbus->arena)) {
        fprintf(stderr, "error: failed to init dbus arena\n");
        return false;
    }

    char *path = getenv(DBUS_SOCKET_ENV);
    if (path == NULL) {
        fprintf(stderr, "error: dbus socket path not found\n");
        return false;
    }

    path += strlen(DBUS_SOCKET_PATH_PREFIX);

    dbus->fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (dbus->fd == -1) {
        fprintf(stderr, "error: failed to open socket\n");
        return false;
    }

    struct sockaddr_un addr = {0};
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (connect(dbus->fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) {
        fprintf(stderr, "error: failed to connect socket\n");
        DBUS_close(dbus);
        return false;
    }

    return true;
}

bool DBUS_close(DBUS *dbus) {
    DBUS_arena_free(&dbus->arena);
    close(dbus->fd);
    return 0;
}

uint32_t DBUS_get_serial() {
    static uint32_t serial = 0;
    return ++serial;
}

DBUS_Type DBUS_GetTypeOfSignature(char sig) {
    for (uint8_t i = 0; i < DBUS_TYPE_TOTAL_COUNT; ++i) {
        if (sig == DBUS_SignatureOfType[i]) return i;
    }
    return DBUS_TYPE_INVALID;
}
// General end

// Primities
ssize_t DBUS_sendmsg(DBUS *dbus, char *buf, size_t len) {
    struct iovec iov[] = {{ .iov_base = buf, .iov_len = len }};

    struct msghdr msg = {
        .msg_iov = iov,
        .msg_iovlen = 1
    };

    return sendmsg(dbus->fd, &msg, MSG_DONTWAIT|MSG_NOSIGNAL);
}

ssize_t DBUS_recvmsg(DBUS *dbus, char *buf, size_t len) {
    struct iovec iov[] = {{ .iov_base = buf, .iov_len = len }};

    struct msghdr msg = {
        .msg_iov = iov,
        .msg_iovlen = 1
    };

    return recvmsg(dbus->fd, &msg, MSG_DONTWAIT|MSG_NOSIGNAL);
}

bool DBUS_wait(DBUS *dbus, uint32_t timeout) {
    // TODO: use return code to defined error type
    struct pollfd pfds[] = {{ .fd = dbus->fd, .events = POLLIN }};
    if (poll(pfds, 1, timeout) == -1) {
        fprintf(stderr, "error: failed to wait dbus\n");
        return false;
    }

    if (!(pfds[0].revents & POLLIN)) {
        fprintf(stderr, "error: msg timeout\n");
        return false;
    }

    if (pfds[0].revents & POLLHUP) {
        fprintf(stderr, "error: dbus closed\n");
        return false;
    }

    return true;
}

// Primitives end

// Auth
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
// Auth end

// Protocol
ssize_t DBUS_parse_field(DBUS *dbus, DBUS_Msg_Field *field, char *buf) {
    (void) dbus;

    field->code = buf[0];
    if (field->code >= DBUS_MSG_FIELD_CODE_TOTAL) return -1;

    field->value.type = DBUS_GetTypeOfSignature(buf[2]);
    if (field->value.type == DBUS_TYPE_INVALID) return -1;

    return 4;
}

ssize_t DBUS_parse_type_value(DBUS *dbus, DBUS_Type_Value *value, char *buf) {
    ssize_t offset = 0;

    switch (value->type) {
        case DBUS_TYPE_INVALID: {
            goto failed;
        } break;
        case DBUS_TYPE_BYTE: {
            value->byte = *(uint8_t*) (buf + offset);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_BOOLEAN: {
            value->uint32 = *(uint32_t*) (buf + offset);
            value->uint32 = value->endian == 'l' ? htole32(value->uint32) : htobe32(value->uint32);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_INT16: {
            value->int16 = *(int16_t*) (buf + offset);
            value->int16 = value->endian == 'l' ? htole16(value->int16) : htobe16(value->int16);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_UINT16: {
            value->uint16 = *(uint16_t*) (buf + offset);
            value->uint16 = value->endian == 'l' ? htole16(value->uint16) : htobe16(value->uint16);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_INT32: {
            value->int32 = *(int32_t*) (buf + offset);
            value->int32 = value->endian == 'l' ? htole32(value->int32) : htobe32(value->int32);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_UNIX_FD:
        case DBUS_TYPE_UINT32: {
            value->uint32 = *(uint32_t*) (buf + offset);
            value->uint32 = value->endian == 'l' ? htole32(value->uint32) : htobe32(value->uint32);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_INT64: {
            value->int64 = *(int64_t*) (buf + offset);
            value->int64 = value->endian == 'l' ? htole64(value->int64) : htobe64(value->int64);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_UINT64: {
            value->uint64 = *(uint64_t*) (buf + offset);
            value->uint64 = value->endian == 'l' ? htole64(value->uint64) : htobe64(value->uint64);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_DOUBLE: {
            value->_double = *(double*) (buf + offset);
            offset += DBUS_TypeAlignment[value->type];
        } break;
        case DBUS_TYPE_SIGNATURE: {
            value->length = buf[offset++];
            value->string = DBUS_arena_alloc(&dbus->arena, value->length);
            if (value->string == NULL) goto failed;
            strncpy(value->string, buf + offset, value->length);
            offset += value->length + 1;
        } break;
        case DBUS_TYPE_OBJECT_PATH: {
            value->length = *(uint32_t*) (buf + offset);
            offset += DBUS_TypeAlignment[DBUS_TYPE_UINT32];
            value->string = DBUS_arena_alloc(&dbus->arena, value->length + 1);
            if (value->string == NULL) goto failed;
            memset(value->string, 0, value->length + 1);
            strncpy(value->string, buf + offset, value->length);
            offset += value->length + 1;
        } break;
        case DBUS_TYPE_STRING: {
            value->length = *(uint32_t*) (buf + offset);
            value->length = value->endian == 'l' ? htole32(value->length) : htobe32(value->length);
            offset += DBUS_TypeAlignment[DBUS_TYPE_UINT32];
            value->string = DBUS_arena_alloc(&dbus->arena, value->length + 1);
            if (value->string == NULL) goto failed;
            memset(value->string, 0, value->length + 1);
            strncpy(value->string, buf + offset, value->length);
            offset += value->length + 1;
        } break;
        case DBUS_TYPE_VARIANT: {
            value->length = buf[offset++];
            value->string = DBUS_arena_alloc(&dbus->arena, value->length);
            if (value->string == NULL) goto failed;
            strncpy(value->string, buf + offset, value->length);
            offset += value->length + 1;
        } break;
        case DBUS_TYPE_STRUCT: { } break;
        case DBUS_TYPE_DICT_ENTRY: { } break;
        case DBUS_TYPE_ARRAY: {
            value->length = *(uint32_t*) (buf + offset);
            offset += DBUS_TypeAlignment[DBUS_TYPE_ARRAY];
        } break;
        default: {
            goto failed;
        } break;
    }

    return offset;

failed:
    return -1;
}

bool DBUS_msg_recv(DBUS *dbus, DBUS_Msg *msg) {
    DBUS_arena_reset(&dbus->arena);

    char header_buf[16] = {0};
    ssize_t bytes = DBUS_recvmsg(dbus, header_buf, sizeof(header_buf));
    if (bytes == -1) {
        fprintf(stderr, "error: failed to receive dbus message\n");
        goto failed;
    }

    if (bytes < 16) {
        fprintf(stderr, "error: receive bad field payload with %ld bytes\n", bytes);
        goto failed;
    }

    msg->header.endianness = header_buf[0];
    msg->header.type = header_buf[1];
    msg->header.flags = header_buf[2];
    msg->header.version = header_buf[3];
    msg->header.length = *(uint32_t*) (header_buf + 4);
    msg->header.serial = *(uint32_t*) (header_buf + 8);

    size_t fieldlen = *(uint32_t*) (header_buf + 12);
    if (fieldlen + msg->header.length > DBUS_MSG_MAX_SIZE - 16) {
        lseek(dbus->fd, fieldlen + msg->header.length, SEEK_SET);
        fprintf(stderr, "error: message is too big: %ld bytes\n", fieldlen + msg->header.length);
        goto failed;
    }

    size_t buflen = msg->header.length + DBUS_alignment(fieldlen, 4);
    char *buf = DBUS_arena_alloc(&dbus->arena, buflen);
    if (buf == NULL) {
        fprintf(stderr, "error: failed to create field buffer\n");
        goto failed;
    }
    memset(buf, 0, buflen);

    bytes = DBUS_recvmsg(dbus, buf, buflen);
    if (bytes == -1) {
        fprintf(stderr, "error: failed to receive field items payload\n");
        goto failed;
    }

    size_t idx = 0;
    while (idx < fieldlen) {
        idx = DBUS_alignment(idx, DBUS_TypeAlignment[DBUS_TYPE_STRUCT]);

        // TODO: parse as byte instead of "parse_field"
        DBUS_Msg_Field field = {0};
        field.value.endian = msg->header.endianness;
        ssize_t offset = DBUS_parse_field(dbus, &field, buf + idx);
        if (offset < 0) goto failed;
        idx += offset;

        // TODO: parse as variant and automatically set its value type
        offset = DBUS_parse_type_value(dbus, &field.value, buf + idx);
        if (offset < 0) goto failed;
        idx += offset;

        da_push(&msg->fields, field);
    }

    msg->body = (char*) DBUS_alignment((uintptr_t) buf + idx, 4);

    return true;

failed:
    fprintf(stderr, "error: failed\n");
    DBUS_arena_reset(&dbus->arena);
    return false;
}

bool DBUS_msg_send(DBUS *dbus, DBUS_Msg msg) {
    DBUS_arena_reset(&dbus->arena);

    char *payload = DBUS_arena_alloc(&dbus->arena, DBUS_MSG_MAX_SIZE);
    if (payload == NULL) goto failed;
    memset(payload, 0, DBUS_MSG_MAX_SIZE);

    payload[0] = msg.header.endianness;
    payload[1] = msg.header.type;
    payload[2] = msg.header.flags;
    payload[3] = msg.header.version;
    *(uint32_t*) (payload + 4) = msg.header.length;
    *(uint32_t*) (payload + 8) = msg.header.serial;

    // TODO: marshal all types value
    uint32_t payload_cur = 16;
    for (size_t i = 0; i < msg.fields.count; ++i) {
        payload_cur = DBUS_alignment(payload_cur, DBUS_TypeAlignment[DBUS_TYPE_STRUCT]);

        DBUS_Msg_Field field = msg.fields.items[i];
        payload[payload_cur++] = field.code;
        payload[payload_cur++] = 1;
        payload[payload_cur++] = DBUS_SignatureOfType[field.value.type];
        payload[payload_cur++] = 0;

        switch (field.value.type) {
            case DBUS_TYPE_SIGNATURE: {
                payload[payload_cur++] = field.value.length;
                strncpy(payload + payload_cur, field.value.string, field.value.length);
                payload_cur += 1 + field.value.length;
            } break;
            case DBUS_TYPE_UINT32: {
                *(uint32_t*) (payload + payload_cur) = field.value.length;
                payload_cur += 4;
            } break;
            case DBUS_TYPE_OBJECT_PATH:
            case DBUS_TYPE_STRING: {
                *(uint32_t*) (payload + payload_cur) = field.value.length;
                payload_cur += 4;
                strncpy(payload + payload_cur, field.value.string, field.value.length);
                payload_cur += 1 + field.value.length;
            } break;
            default: {
                fprintf(stderr, "error: unknown type: %d\n", DBUS_SignatureOfType[field.value.type]);
                goto failed;
            } break;
        }
    }

    *(uint32_t*) (payload + 12) = payload_cur - 16;
    payload_cur = DBUS_alignment(payload_cur, 8);

    if (msg.header.length > 0) {
        for (size_t i = 0; i < msg.header.length; ++i) {
            payload[payload_cur + i] = msg.body[i];
        }
        payload_cur += msg.header.length;
    }

    ssize_t bytes = DBUS_sendmsg(dbus, payload, payload_cur);
    if (bytes == -1) {
        fprintf(stderr, "error: failed to send msg payload\n");
        goto failed;
    }

    DBUS_arena_reset(&dbus->arena);
    return true;

failed:
    fprintf(stderr, "error: failed\n");
    DBUS_arena_reset(&dbus->arena);
    return false;
}
// Protocol end

#endif

#endif
