#ifndef __DBUS_PROTOCOL_H
#define __DBUS_PROTOCOL_H

#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/un.h>
#include <sys/socket.h>
#include <netinet/in.h>

// Core Types

const uint8_t DBUS_PROTOCOL_VERSION = 1;

typedef enum {
    DBUS_ENDIAN_LITTLE = 'l',
    DBUS_ENDIAN_BIG = 'B',
} DBUS_Endian;

typedef enum {
    DBUS_TYPE_INVALID,
    DBUS_TYPE_BYTE,
    DBUS_TYPE_BOOLEAN,
    DBUS_TYPE_INT16,
    DBUS_TYPE_UINT16,
    DBUS_TYPE_INT32,
    DBUS_TYPE_UINT32,
    DBUS_TYPE_INT64,
    DBUS_TYPE_UINT64,
    DBUS_TYPE_DOUBLE,
    DBUS_TYPE_STRING,
    DBUS_TYPE_OBJECT_PATH,
    DBUS_TYPE_SIGNATURE,
    DBUS_TYPE_ARRAY,
    DBUS_TYPE_STRUCT,
    DBUS_TYPE_VARIANT,
    DBUS_TYPE_DICT_ENTRY,
    DBUS_TYPE_UNIX_FD,
    DBUS_TYPE_TOTAL
} dbus_type_t;

typedef enum {
    DBUS_MSG_TYPE_INVALID,
    DBUS_MSG_TYPE_METHOD_CALL,
    DBUS_MSG_TYPE_METHOD_RETURN,
    DBUS_MSG_TYPE_ERROR,
    DBUS_MSG_TYPE_SIGNAL,
    DBUS_MSG_TYPE_TOTAL
} DBUS_Msg_Type;

typedef enum {
   DBUS_MSG_FLAG_NO_REPLY_EXPECTED = 0x1,
   DBUS_MSG_FLAG_NO_AUTO_START = 0x2,
   DBUS_MSG_FLAG_ALLOW_INTERACTIVE_AUTHORIZATION = 0x4 
} DBUS_Msg_Flag;

typedef enum {
    DBUS_FIELD_CODE_INVALID,
    DBUS_FIELD_CODE_PATH,
    DBUS_FIELD_CODE_INTERFACE,
    DBUS_FIELD_CODE_MEMBER,
    DBUS_FIELD_CODE_ERROR_NAME,
    DBUS_FIELD_CODE_REPLY_SERIAL,
    DBUS_FIELD_CODE_DESTINATION,
    DBUS_FIELD_CODE_SENDER,
    DBUS_FIELD_CODE_SIGNATURE,
    DBUS_FIELD_CODE_UNIX_FD,
    DBUS_FIELD_CODE_TOTAL
} DBUS_Field_Code;

const char *dbus_type_signature[] = {
    [DBUS_TYPE_INVALID]     = " ",
    [DBUS_TYPE_BYTE]        = "y",
    [DBUS_TYPE_BOOLEAN]     = "b",
    [DBUS_TYPE_INT16]       = "n",
    [DBUS_TYPE_UINT16]      = "q",
    [DBUS_TYPE_INT32]       = "i",
    [DBUS_TYPE_UINT32]      = "u",
    [DBUS_TYPE_INT64]       = "x",
    [DBUS_TYPE_UINT64]      = "t",
    [DBUS_TYPE_DOUBLE]      = "d",
    [DBUS_TYPE_STRING]      = "s",
    [DBUS_TYPE_OBJECT_PATH] = "o",
    [DBUS_TYPE_SIGNATURE]   = "g",
    [DBUS_TYPE_ARRAY]       = "a",
    [DBUS_TYPE_STRUCT]      = "r", // 'r' must be implementation only and shown as '(' and ')'
    [DBUS_TYPE_VARIANT]     = "v",
    [DBUS_TYPE_DICT_ENTRY]  = "e", // 'e' must be implementation only and shown as '{' and '}'
    [DBUS_TYPE_UNIX_FD]     = "h"
};

const char *dbus_type_label[] = {
    [DBUS_TYPE_INVALID]     = "<invalid>",
    [DBUS_TYPE_BYTE]        = "<byte>",
    [DBUS_TYPE_BOOLEAN]     = "<boolean>",
    [DBUS_TYPE_INT16]       = "<int16>",
    [DBUS_TYPE_UINT16]      = "<uint16>",
    [DBUS_TYPE_INT32]       = "<int32>",
    [DBUS_TYPE_UINT32]      = "<uint32>",
    [DBUS_TYPE_INT64]       = "<int64>",
    [DBUS_TYPE_UINT64]      = "<uint64>",
    [DBUS_TYPE_DOUBLE]      = "<double>",
    [DBUS_TYPE_STRING]      = "<string>",
    [DBUS_TYPE_OBJECT_PATH] = "<object-path>",
    [DBUS_TYPE_SIGNATURE]   = "<signature>",
    [DBUS_TYPE_ARRAY]       = "<array>",
    [DBUS_TYPE_STRUCT]      = "<struct>",
    [DBUS_TYPE_VARIANT]     = "<variant>",
    [DBUS_TYPE_DICT_ENTRY]  = "<dict>",
    [DBUS_TYPE_UNIX_FD]     = "<fd>"
};

uint8_t dbus_type_alignment[] = {
    [DBUS_TYPE_INVALID]     = 0,
    [DBUS_TYPE_BYTE]        = 1,
    [DBUS_TYPE_BOOLEAN]     = 4,
    [DBUS_TYPE_INT16]       = 2,
    [DBUS_TYPE_UINT16]      = 2,
    [DBUS_TYPE_INT32]       = 4,
    [DBUS_TYPE_UINT32]      = 4,
    [DBUS_TYPE_INT64]       = 8,
    [DBUS_TYPE_UINT64]      = 8,
    [DBUS_TYPE_DOUBLE]      = 8,
    [DBUS_TYPE_STRING]      = 4,
    [DBUS_TYPE_OBJECT_PATH] = 4,
    [DBUS_TYPE_SIGNATURE]   = 1,
    [DBUS_TYPE_ARRAY]       = 4,
    [DBUS_TYPE_STRUCT]      = 8,
    [DBUS_TYPE_VARIANT]     = 1,
    [DBUS_TYPE_DICT_ENTRY]  = 8,
    [DBUS_TYPE_UNIX_FD]     = 4
};

uint8_t dbus_type_size[] = {
    [DBUS_TYPE_INVALID]     = 0,
    [DBUS_TYPE_BYTE]        = 1,
    [DBUS_TYPE_BOOLEAN]     = 4,
    [DBUS_TYPE_INT16]       = 2,
    [DBUS_TYPE_UINT16]      = 2,
    [DBUS_TYPE_INT32]       = 4,
    [DBUS_TYPE_UINT32]      = 4,
    [DBUS_TYPE_INT64]       = 8,
    [DBUS_TYPE_UINT64]      = 8,
    [DBUS_TYPE_DOUBLE]      = 8,
    [DBUS_TYPE_STRING]      = 4,
    [DBUS_TYPE_OBJECT_PATH] = 4,
    [DBUS_TYPE_SIGNATURE]   = 1,
    [DBUS_TYPE_ARRAY]       = 4,
    [DBUS_TYPE_STRUCT]      = 0,
    [DBUS_TYPE_VARIANT]     = 1,
    [DBUS_TYPE_DICT_ENTRY]  = 0,
    [DBUS_TYPE_UNIX_FD]     = 4
};

const char *dbus_msg_type_label[] = {
    [DBUS_MSG_TYPE_INVALID]       = "<invalid>",
    [DBUS_MSG_TYPE_METHOD_CALL]   = "<method-call>",
    [DBUS_MSG_TYPE_METHOD_RETURN] = "<method-return>",
    [DBUS_MSG_TYPE_ERROR]         = "<error>",
    [DBUS_MSG_TYPE_SIGNAL]        = "<signal>",
};

const char *dbus_field_code_label[] = {
    [DBUS_FIELD_CODE_INVALID]      = "<invalid>",
    [DBUS_FIELD_CODE_PATH]         = "<path>",
    [DBUS_FIELD_CODE_INTERFACE]    = "<interface>",
    [DBUS_FIELD_CODE_MEMBER]       = "<member>",
    [DBUS_FIELD_CODE_ERROR_NAME]   = "<error-name>",
    [DBUS_FIELD_CODE_REPLY_SERIAL] = "<reply-serial>",
    [DBUS_FIELD_CODE_DESTINATION]  = "<destination>",
    [DBUS_FIELD_CODE_SENDER]       = "<sender>",
    [DBUS_FIELD_CODE_SIGNATURE]    = "<signature>",
    [DBUS_FIELD_CODE_UNIX_FD]      = "<unix-fd>",
};

const dbus_type_t dbus_field_code_type[] = {
    [DBUS_FIELD_CODE_INVALID]      = DBUS_TYPE_INVALID,
    [DBUS_FIELD_CODE_PATH]         = DBUS_TYPE_OBJECT_PATH,
    [DBUS_FIELD_CODE_INTERFACE]    = DBUS_TYPE_STRING,
    [DBUS_FIELD_CODE_MEMBER]       = DBUS_TYPE_STRING,
    [DBUS_FIELD_CODE_ERROR_NAME]   = DBUS_TYPE_STRING,
    [DBUS_FIELD_CODE_REPLY_SERIAL] = DBUS_TYPE_UINT32,
    [DBUS_FIELD_CODE_DESTINATION]  = DBUS_TYPE_STRING,
    [DBUS_FIELD_CODE_SENDER]       = DBUS_TYPE_STRING,
    [DBUS_FIELD_CODE_SIGNATURE]    = DBUS_TYPE_SIGNATURE,
    [DBUS_FIELD_CODE_UNIX_FD]      = DBUS_TYPE_UINT32,
};

// API Types

struct dbus_buffer_t {
    char *data;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_value_t {
    dbus_type_t type;
    char *string;
    union {
        uint8_t uint8;
        uint16_t uint16;
        int16_t int16;
        uint32_t uint32;
        int32_t int32;
        uint64_t uint64;
        int64_t int64;
        double _double;
    };
};

struct dbus_t {
    int fd;
    uint32_t serial;
    char *name;
    uint32_t name_length;
};

struct dbus_msg_t {
    uint8_t endian;
    uint8_t type;
    uint8_t flags;
    uint8_t version;
    uint32_t body_bytes;
    uint32_t serial;
    uint32_t fields_bytes;
    struct dbus_value_t fields[DBUS_FIELD_CODE_TOTAL];
    struct dbus_buffer_t body;
};

uint32_t dbus_alignment(uint32_t operand, uint8_t base);

int dbus_init(struct dbus_t *dbus, const char *path);
int dbus_serial_next(struct dbus_t *dbus, uint32_t *serial);

int dbus_type_get_size(dbus_type_t type, uint32_t *bytes);

int dbus_value_get_size(struct dbus_value_t value, uint32_t *bytes);
int dbus_value_marshal(struct dbus_value_t value, struct dbus_buffer_t *buf);
int dbus_value_unmarshal(struct dbus_value_t *value, struct dbus_buffer_t *buf);
int dbus_value_free(struct dbus_value_t *value);

int dbus_message_fields_get_size(struct dbus_msg_t msg, uint32_t *bytes);
int dbus_message_marshal(struct dbus_msg_t msg, struct dbus_buffer_t *buf);
int dbus_message_header_unmarshal(struct dbus_msg_t *msg, struct dbus_buffer_t *buf);
int dbus_message_fields_unmarshal(struct dbus_msg_t *msg, struct dbus_buffer_t *buf);
int dbus_message_free(struct dbus_msg_t *msg);

int dbus_send(struct dbus_t *dbus, struct dbus_msg_t msg);
int dbus_receive(struct dbus_t *dbus, struct dbus_msg_t *msg);

#define DBUS_VALUE_BYTE(value) ((struct dbus_value_t) { .type = DBUS_TYPE_BYTE, .uint8 = (value) })
#define DBUS_VALUE_UINT32(value) ((struct dbus_value_t) { .type = DBUS_TYPE_UINT32, .uint32 = (value) })
#define DBUS_VALUE_PATH(path) ((struct dbus_value_t) { .type = DBUS_TYPE_OBJECT_PATH, .string = path, .uint32 = strlen(path) })
#define DBUS_VALUE_STRING(path) ((struct dbus_value_t) { .type = DBUS_TYPE_STRING, .string = path, .uint32 = strlen(path) })
#define DBUS_VALUE_VARIANT(signature) ((struct dbus_value_t) { .type = DBUS_TYPE_VARIANT, .string = signature, .uint32 = strlen(signature) })
#define DBUS_VALUE_STRUCT ((struct dbus_value_t) { .type = DBUS_TYPE_STRUCT })

#define DBUS_INIT_BYTE ((struct dbus_value_t) { .type = DBUS_TYPE_BYTE })
#define DBUS_INIT_UINT32 ((struct dbus_value_t) { .type = DBUS_TYPE_UINT32 })
#define DBUS_INIT_PATH ((struct dbus_value_t) { .type = DBUS_TYPE_OBJECT_PATH })
#define DBUS_INIT_STRING ((struct dbus_value_t) { .type = DBUS_TYPE_STRING })
#define DBUS_INIT_VARIANT ((struct dbus_value_t) { .type = DBUS_TYPE_VARIANT })
#define DBUS_INIT_STRUCT ((struct dbus_value_t) { .type = DBUS_TYPE_STRUCT })
#define DBUS_INIT_ARRAY ((struct dbus_value_t) { .type = DBUS_TYPE_ARRAY })

#if defined(DBUS_IMPLEMENTATION)

uint32_t dbus_alignment(uint32_t operand, uint8_t base) {
    return (operand + (base - 1)) & ~(base - 1);
}

int dbus_init(struct dbus_t *dbus, const char *path) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) return -1;

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (connect(fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }

    write(fd, "\0", 1);
    write(fd, "AUTH EXTERNAL 31303030\r\n", strlen("AUTH EXTERNAL 31303030\r\n"));
    write(fd, "NEGOTIATE_UNIX_FD\r\n", strlen("NEGOTIATE_UNIX_FD\r\n"));
    write(fd, "BEGIN\r\n", strlen("BEGIN\r\n"));

    char buf[128] = {0};
    if (read(fd, buf, 128) == -1) {
        close(fd);
        return -1;
    }

    if (strncmp(buf, "OK", 2) != 0) {
        close(fd);
        return 11;
    }

    dbus->fd = fd;
    return 0;
}

int dbus_serial_next(struct dbus_t *dbus, uint32_t *serial) {
    *serial = ++dbus->serial;
    return 0;
}

int dbus_type_get_size(dbus_type_t type, uint32_t *bytes) {
    *bytes = dbus_type_size[type];
    return 0;
}

int dbus_value_get_size(struct dbus_value_t value, uint32_t *bytes) {
    if (dbus_type_get_size(value.type, bytes) != 0) return -1;

    switch (value.type) {
        case DBUS_TYPE_STRING:
        case DBUS_TYPE_OBJECT_PATH: {
            *bytes += value.uint32 + 1;
        } break;
        case DBUS_TYPE_SIGNATURE:
        case DBUS_TYPE_VARIANT: {
            *bytes += value.uint8 + 1;
        } break;
        default: break;
    }

    return 0;
}

int dbus_value_marshal(struct dbus_value_t value, struct dbus_buffer_t *buf) {
    if (value.type == DBUS_TYPE_INVALID) return -1;

    uint32_t bytes = 0;
    if (dbus_value_get_size(value, &bytes) != 0) return -1;

    uint32_t alignment = dbus_alignment(buf->count, dbus_type_alignment[value.type]);
    if (alignment + bytes > buf->capacity) return -1;
    buf->count = alignment;

    switch (value.type) {
        case DBUS_TYPE_BYTE: {
            *(buf->data + buf->count) = value.uint8;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_BOOLEAN: {
            *(buf->data + buf->count) = value.uint32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT16: {
            *(buf->data + buf->count) = value.uint16;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT16: {
            *(buf->data + buf->count) = value.uint16;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT32: {
            *(buf->data + buf->count) = value.uint32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT32: {
            *(buf->data + buf->count) = value.uint32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT64: {
            *(buf->data + buf->count) = value.uint64;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT64: {
            *(buf->data + buf->count) = value.uint64;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_DOUBLE: {
            *(buf->data + buf->count) = value._double;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UNIX_FD: {
            *(buf->data + buf->count) = value.uint64;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_STRING:
        case DBUS_TYPE_OBJECT_PATH: {
            *(buf->data + buf->count) = value.uint32;
            buf->count += 4;
            strncpy(buf->data + buf->count, value.string, value.uint32);
            buf->count += value.uint32 + 1;
        } break;
        case DBUS_TYPE_SIGNATURE:
        case DBUS_TYPE_VARIANT: {
            *(buf->data + buf->count) = value.uint8;
            buf->count += 1;
            strncpy(buf->data + buf->count, value.string, value.uint8);
            buf->count += value.uint8 + 1;
        } break;
        default: break;
    }

    return 0;
}

int dbus_value_unmarshal(struct dbus_value_t *value, struct dbus_buffer_t *buf) {
    if (value->type == DBUS_TYPE_INVALID) return -1;

    uint32_t bytes = 0;
    if (dbus_type_get_size(value->type, &bytes) != 0) return -1;

    uint32_t alignment = dbus_alignment(buf->count, dbus_type_alignment[value->type]);
    if (alignment + bytes > buf->capacity) {
        value->type = DBUS_TYPE_INVALID;
        return -1;
    }
    buf->count = alignment;

    switch (value->type) {
        case DBUS_TYPE_BYTE: {
            value->uint8 = *(uint8_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_BOOLEAN: {
            value->uint32 = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT16: {
            value->uint16 = *(uint16_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT16: {
            value->uint16 = *(uint16_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT32: {
            value->uint32 = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT32: {
            value->uint32 = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT64: {
            value->uint64 = *(uint64_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT64: {
            value->uint64 = *(uint64_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_DOUBLE: {
            value->_double = *(double*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UNIX_FD: {
            value->uint64 = *(uint64_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_STRING:
        case DBUS_TYPE_OBJECT_PATH: {
            value->uint32 = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes;
            value->string = malloc(value->uint32 + 1);
            if (value->string == NULL) return -1;
            strncpy(value->string, buf->data + buf->count, value->uint32 + 1);
            buf->count += value->uint32 + 1;
        } break;
        case DBUS_TYPE_SIGNATURE:
        case DBUS_TYPE_VARIANT: {
            value->uint8 = *(uint8_t*)(buf->data + buf->count);
            buf->count += bytes;
            value->string = malloc(value->uint8 + 1);
            if (value->string == NULL) return -1;
            strncpy(value->string, buf->data + buf->count, value->uint8 + 1);
            buf->count += value->uint8 + 1;
        } break;
        case DBUS_TYPE_ARRAY: {
            value->uint32 = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes;
        } break;
        case DBUS_TYPE_STRUCT:
        case DBUS_TYPE_DICT_ENTRY: {
            buf->count = dbus_alignment(buf->count, 8);
        } break;
        default: break;
    }

    return 0;
}

int dbus_value_free(struct dbus_value_t *value) {
    if (value->string != NULL) {
        free(value->string);
        value->string = NULL;
    }

    return 0;
}

int dbus_message_fields_get_size(struct dbus_msg_t msg, uint32_t *bytes) {
    for (uint32_t i = 0; i < DBUS_FIELD_CODE_TOTAL; ++i) {
        struct dbus_value_t value = msg.fields[i];
        if (value.type == DBUS_TYPE_INVALID) continue;

        uint32_t value_bytes = 0;
        if (dbus_value_get_size(value, &value_bytes) != 0) return -1;

        *bytes = dbus_alignment(*bytes, dbus_type_alignment[DBUS_TYPE_STRUCT]);
        *bytes += dbus_type_size[DBUS_TYPE_BYTE];
        *bytes += dbus_type_size[DBUS_TYPE_VARIANT] + 2;
        *bytes += value_bytes;
    }

    return 0;
}

int dbus_message_marshal(struct dbus_msg_t msg, struct dbus_buffer_t *buf) {
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.endian), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.type), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.flags), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.version), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.body_bytes), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.serial), buf) != 0) return -1;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.fields_bytes), buf) != 0) return -1;

    for (uint32_t i = 0; i < DBUS_FIELD_CODE_TOTAL; ++i) {
        struct dbus_value_t value = msg.fields[i];
        if (value.type == DBUS_TYPE_INVALID) continue;

        char *sig = (char*) dbus_type_signature[value.type];

        if (dbus_value_marshal(DBUS_VALUE_STRUCT, buf) != 0) return -1;
        if (dbus_value_marshal(DBUS_VALUE_BYTE(i), buf) != 0) return -1;
        if (dbus_value_marshal(DBUS_VALUE_VARIANT(sig), buf) != 0) return -1;
        if (dbus_value_marshal(value, buf) != 0) return -1;
    }

    buf->count = dbus_alignment(buf->count, 8);

    return 0;
}

int dbus_message_header_unmarshal(struct dbus_msg_t *msg, struct dbus_buffer_t *buf) {
    struct dbus_value_t endian = DBUS_INIT_BYTE;
    struct dbus_value_t type = DBUS_INIT_BYTE;
    struct dbus_value_t flags = DBUS_INIT_BYTE;
    struct dbus_value_t version = DBUS_INIT_BYTE;
    struct dbus_value_t body_bytes = DBUS_INIT_UINT32;
    struct dbus_value_t serial = DBUS_INIT_UINT32;
    struct dbus_value_t fields_bytes = DBUS_INIT_UINT32;

    if (dbus_value_unmarshal(&endian, buf) != 0) return -1;
    if (dbus_value_unmarshal(&type, buf) != 0) return -1;
    if (dbus_value_unmarshal(&flags, buf) != 0) return -1;
    if (dbus_value_unmarshal(&version, buf) != 0) return -1;
    if (dbus_value_unmarshal(&body_bytes, buf) != 0) return -1;
    if (dbus_value_unmarshal(&serial, buf) != 0) return -1;
    if (dbus_value_unmarshal(&fields_bytes, buf) != 0) return -1;

    msg->endian = endian.uint8;
    msg->type = type.uint8;
    msg->flags = flags.uint8;
    msg->version = version.uint8;
    msg->body_bytes = body_bytes.uint32;
    msg->serial = serial.uint32;
    msg->fields_bytes = fields_bytes.uint32;

    return 0;
}

int dbus_message_fields_unmarshal(struct dbus_msg_t *msg, struct dbus_buffer_t *buf) {
    if (msg->fields_bytes == 0) return -1;
    if (buf->count + msg->fields_bytes > buf->capacity) return -1;

    uint32_t fields_end = buf->count + msg->fields_bytes;

    while (buf->count < fields_end) {
        struct dbus_value_t _struct = DBUS_INIT_STRUCT;
        struct dbus_value_t code = DBUS_INIT_BYTE;
        struct dbus_value_t variant = DBUS_INIT_VARIANT;
        struct dbus_value_t value = {0};

        if (dbus_value_unmarshal(&_struct, buf) != 0) return -1;
        if (dbus_value_unmarshal(&code, buf) != 0) return -1;
        if (dbus_value_unmarshal(&variant, buf) != 0) return -1;

        value.type = dbus_field_code_type[code.uint8];
        if (dbus_value_unmarshal(&value, buf) != 0) return -1;

        free(variant.string);
        msg->fields[code.uint8] = value;
    }

    return 0;
}

int dbus_message_free(struct dbus_msg_t *msg) {
    for (uint32_t i = 0; i < DBUS_FIELD_CODE_TOTAL; ++i) {
        struct dbus_value_t *value = &msg->fields[i];
        if (dbus_value_free(value) != 0) return -1;
    }
    return 0;
}

int dbus_send(struct dbus_t *dbus, struct dbus_msg_t msg) {
    if (dbus_message_fields_get_size(msg, &msg.fields_bytes) != 0) return 1;

    struct dbus_buffer_t buf = {0};
    buf.capacity = 16 + msg.fields_bytes;
    buf.data = malloc(buf.capacity);

    if (dbus_message_marshal(msg, &buf) != 0) return 1;

    write(dbus->fd, buf.data, buf.count);
    return 0;
}

int dbus_receive(struct dbus_t *dbus, struct dbus_msg_t *msg) {
    ssize_t bytes = 0;

    char receive[16] = {0};
    struct dbus_buffer_t buf_header = {0};
    buf_header.capacity = 16;
    buf_header.data = receive;

    bytes = read(dbus->fd, buf_header.data, buf_header.capacity);
    if (bytes == -1) return -1;
    if (dbus_message_header_unmarshal(msg, &buf_header) != 0) return -1;

    struct dbus_buffer_t buf_message = {0};
    buf_message.capacity = dbus_alignment(msg->body_bytes, 8) + msg->fields_bytes;
    buf_message.data = malloc(buf_message.capacity);

    bytes = read(dbus->fd, buf_message.data, buf_message.capacity);
    if (bytes == -1) goto fail;
    if (dbus_message_fields_unmarshal(msg, &buf_message) != 0) goto fail;

    msg->body.data = buf_message.data;
    msg->body.count = dbus_alignment(buf_message.count, 8);
    msg->body.capacity = buf_message.capacity;

    return 0;

fail:
    free(buf_message.data);
    return -1;
}

#endif // DBUS_IMPLEMENTATION

#endif // __DBUS_PROTOCOL_H
