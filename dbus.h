#ifndef __DBUS_H
#define __DBUS_H

#include <stdint.h>
#include <pthread.h>

#define da_push(arr, item) do { \
        if ((arr).items == NULL) { \
            (arr).count = 0; \
            (arr).capacity = 255; \
            (arr).items = malloc(sizeof(item) * (arr).capacity); \
        } \
        if ((arr).count == (arr).capacity) { \
            (arr).capacity *= 1.5f; \
            (arr).items = realloc((arr).items, sizeof(item) * (arr).capacity); \
        } \
        (arr).items[(arr).count++] = item; \
    } while (0);

#define da_free(arr) free((arr).items);

#define DBUS_TIME_NANO_SECONDS (1)
#define DBUS_TIME_MICRO_SECONDS (DBUS_TIME_NANO_SECONDS * 1000)
#define DBUS_TIME_MILI_SECONDS (DBUS_TIME_MICRO_SECONDS * 1000)
#define DBUS_TIME_SECONDS (DBUS_TIME_MILI_SECONDS * 1000)

#ifndef DBUSDEF
#ifdef DBUS_STATIC
#define DBUSDEF static
#else
#define DBUSDEF extern
#endif
#endif

// Core Types

#define DBUS_PROTOCOL_VERSION 1;

enum dbus_endian {
    DBUS_ENDIAN_LITTLE = 'l',
    DBUS_ENDIAN_BIG = 'B',
};

enum dbus_type {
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
};

enum dbus_msg_type {
    DBUS_MSG_TYPE_INVALID,
    DBUS_MSG_TYPE_METHOD_CALL,
    DBUS_MSG_TYPE_METHOD_RETURN,
    DBUS_MSG_TYPE_ERROR,
    DBUS_MSG_TYPE_SIGNAL,
    DBUS_MSG_TYPE_TOTAL
};

enum dbus_msg_flag {
   DBUS_MSG_FLAG_NO_REPLY_EXPECTED = 0x1,
   DBUS_MSG_FLAG_NO_AUTO_START = 0x2,
   DBUS_MSG_FLAG_ALLOW_INTERACTIVE_AUTHORIZATION = 0x4 
};

enum dbus_field_code {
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
};

// API Types

// Timeout in seconds to wait receive message reply after sent
// Default: 1 second
#ifndef DBUS_WAIT_REPLY_TIMEOUT_NS
#define DBUS_WAIT_REPLY_TIMEOUT_NS (1 * DBUS_TIME_SECONDS)
#endif

enum dbus_status {
    DBUS_STATUS_OK,
    DBUS_STATUS_ERROR,
};

struct dbus_buffer {
    char *data;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_string_array {
    char **items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_value {
    enum dbus_type type;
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

struct dbus_value_list {
    struct dbus_value *items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_msg {
    uint8_t endian;
    uint8_t type;
    uint8_t flags;
    uint8_t version;
    uint32_t body_bytes;
    uint32_t serial;
    uint32_t fields_bytes;
    struct dbus_value fields[DBUS_FIELD_CODE_TOTAL];
    struct dbus_value_list body;
    struct dbus_buffer buf; // allocated buffer from fields and body section
};

struct dbus_pending {
    uint32_t serial;
    struct dbus_msg *reply;
    bool completed;
    pthread_cond_t cond;
};

struct dbus_pendings {
    struct dbus_pending **items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_signal {
    char *sender;
    char *interface;
    char *member;
    void (*handler)(void *data);
    void *data;
};

struct dbus_signals {
    struct dbus_signal *items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_signal_received {
    struct dbus_msg msg;
    uint32_t signal_index;
};

struct dbus_signals_ready {
    struct dbus_signal_received *items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_signal_data {
    struct dbus *dbus;
    struct dbus_msg msg;
    void *data;
};

struct dbus_method_data {
    struct dbus *dbus;
    void *data;
    struct dbus_msg msg;
};

struct dbus_method {
    char *member;
    char *interface;
    void (*handler)(struct dbus_method_data *data);
    void *data;
};

struct dbus_method_ready {
    struct dbus_msg msg;
    uint32_t index;
};

struct dbus_methods_ready {
    struct dbus_method_ready *items;
    uint32_t count;
    uint32_t capacity;
};

struct dbus_methods {
    struct dbus_method *items;
    uint32_t count;
    uint32_t capacity;
    struct dbus_methods_ready ready;
};

struct dbus {
    int fd;
    uint32_t serial;
    char *name;
    uint32_t name_length;
    struct dbus_pendings pendings;
    struct dbus_signals signals;
    struct dbus_signals_ready signals_ready;
    struct dbus_methods methods;
    pthread_mutex_t mut;
};

DBUSDEF uint32_t dbus_alignment(uint32_t operand, uint8_t base);
DBUSDEF void* dbus_worker(void *data);

DBUSDEF enum dbus_status dbus_init(struct dbus *dbus, const char *path);
DBUSDEF void dbus_serial_next(struct dbus *dbus, uint32_t *serial);
DBUSDEF enum dbus_status dbus_handle_method(struct dbus *dbus, struct dbus_msg msg);
DBUSDEF enum dbus_status dbus_handle_reply(struct dbus *dbus, struct dbus_msg msg);
DBUSDEF enum dbus_status dbus_handle_signal(struct dbus *dbus, struct dbus_msg msg);
DBUSDEF enum dbus_status dbus_handle_ready_signals(struct dbus *dbus);
DBUSDEF enum dbus_status dbus_handle_ready_methods(struct dbus *dbus);

DBUSDEF enum dbus_status dbus_type_get_size(enum dbus_type type, uint32_t *bytes);

DBUSDEF enum dbus_status dbus_value_get_size(struct dbus_value value, uint32_t *bytes);
DBUSDEF enum dbus_status dbus_value_marshal(struct dbus_value value, struct dbus_buffer *buf);
DBUSDEF enum dbus_status dbus_value_unmarshal(struct dbus_value *value, struct dbus_buffer *buf);
DBUSDEF enum dbus_status dbus_value_unmarshal_skip(enum dbus_type type, struct dbus_buffer *buf);

DBUSDEF enum dbus_status dbus_message_fields_get_size(struct dbus_msg msg, uint32_t *bytes);
DBUSDEF enum dbus_status dbus_message_body_get_size(struct dbus_msg msg, uint32_t *bytes);
DBUSDEF enum dbus_status dbus_message_marshal(struct dbus_msg msg, struct dbus_buffer *buf);
DBUSDEF enum dbus_status dbus_message_header_unmarshal(struct dbus_msg *msg, struct dbus_buffer *buf);
DBUSDEF enum dbus_status dbus_message_fields_unmarshal(struct dbus_msg *msg, struct dbus_buffer *buf);
DBUSDEF enum dbus_status dbus_message_free(struct dbus_msg *msg);

DBUSDEF enum dbus_status dbus_send(struct dbus *dbus, struct dbus_msg msg, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_receive(struct dbus *dbus, struct dbus_msg *msg);

// Dbus Functions Calls

DBUSDEF enum dbus_status dbus_call_hello(struct dbus *dbus);
DBUSDEF enum dbus_status dbus_call_list_names(struct dbus *dbus, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_call_set_property(struct dbus *dbus, char *path, char *destination, char *interface, char *property, struct dbus_value_list value, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_call_get_property(struct dbus *dbus, char *path, char *destination, char *interface, char *property, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_call_get_name_owner(struct dbus *dbus, char *owner, struct dbus_msg *reply);

enum dbus_match_rule_kind {
    DBUS_MATCH_RULE_TYPE,
    DBUS_MATCH_RULE_SENDER,
    DBUS_MATCH_RULE_INTERFACE,
    DBUS_MATCH_RULE_MEMBER,
    DBUS_MATCH_RULE_PATH,
    DBUS_MATCH_RULE_DESTINATION,
    DBUS_MATCH_RULE_TOTAL
};

struct dbus_match_rule_field {
    enum dbus_match_rule_kind kind;
    char *value;
};

#define DBUS_MATCH_FIELD_TYPE(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_TYPE, .value = str })
#define DBUS_MATCH_FIELD_SENDER(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_SENDER, .value = str })
#define DBUS_MATCH_FIELD_INTERFACE(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_INTERFACE, .value = str })
#define DBUS_MATCH_FIELD_MEMBER(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_MEMBER, .value = str })
#define DBUS_MATCH_FIELD_PATH(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_PATH, .value = str })
#define DBUS_MATCH_FIELD_DESTINATION(str) ((struct dbus_match_rule_field) { .kind = DBUS_MATCH_RULE_DESTINATION, .value = str })

// TODO: use fixed array size instead dynamic
struct dbus_match_rule {
    struct dbus_match_rule_field *items;
    uint32_t count;
    uint32_t capacity;
};

DBUSDEF enum dbus_status dbus_call_match_rule_add(struct dbus *dbus, struct dbus_match_rule rule, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_call_match_rule_remove(struct dbus *dbus, struct dbus_match_rule rule, struct dbus_msg *reply);
DBUSDEF enum dbus_status dbus_call_signal_add(struct dbus *dbus, struct dbus_signal signal);
DBUSDEF enum dbus_status dbus_call_signal_remove(struct dbus *dbus, struct dbus_signal signal);

// Setup methods
DBUSDEF enum dbus_status dbus_client_method_add(struct dbus *dbus, struct dbus_method method);
DBUSDEF enum dbus_status dbus_client_method_remove(struct dbus *dbus, struct dbus_method method);

// Reply helpers

DBUSDEF enum dbus_status dbus_client_reply_error(struct dbus *dbus, uint32_t serial, char *destination, char *error_name, char *error_description);

#ifndef DBUS_TEMP_CAPACITY
#define DBUS_TEMP_CAPACITY (4 * 1024 * 1024)
#endif

DBUSDEF void *dbus_temp_alloc(size_t size);
DBUSDEF size_t dbus_temp_save(void);
DBUSDEF void dbus_temp_rewind(size_t mark);
DBUSDEF void *dbus_temp_vsnprintf(char *fmt, va_list ap);

enum dbus_log_level {
    DBUS_LOG_INFO,
    DBUS_LOG_WARNING,
    DBUS_LOG_ERROR,
    DBUS_LOG_NONE
};

typedef void (dbus_log_handler)(enum dbus_log_level level, char *fmt, va_list args);
DBUSDEF void dbus_set_log_handler(dbus_log_handler *handler);
DBUSDEF dbus_log_handler *dbus_get_log_handler(void);
DBUSDEF void dbus_log(enum dbus_log_level level, char *fmt, ...);

#define DBUS_VALUE_BOOLEAN(value) ((struct dbus_value) { .type = DBUS_TYPE_BOOLEAN, .uint32 = (value) })
#define DBUS_VALUE_BYTE(value) ((struct dbus_value) { .type = DBUS_TYPE_BYTE, .uint8 = (value) })
#define DBUS_VALUE_INT16(value) ((struct dbus_value) { .type = DBUS_TYPE_INT16, .uint16 = (value) })
#define DBUS_VALUE_UINT16(value) ((struct dbus_value) { .type = DBUS_TYPE_UINT16, .uint16 = (value) })
#define DBUS_VALUE_INT32(value) ((struct dbus_value) { .type = DBUS_TYPE_INT32, .uint32 = (value) })
#define DBUS_VALUE_UINT32(value) ((struct dbus_value) { .type = DBUS_TYPE_UINT32, .uint32 = (value) })
#define DBUS_VALUE_INT64(value) ((struct dbus_value) { .type = DBUS_TYPE_INT64, .uint64 = (value) })
#define DBUS_VALUE_UINT64(value) ((struct dbus_value) { .type = DBUS_TYPE_UINT64, .uint64 = (value) })
#define DBUS_VALUE_DOUBLE(value) ((struct dbus_value) { .type = DBUS_TYPE_DOUBLE, ._double = (value) })
#define DBUS_VALUE_PATH(path) ((struct dbus_value) { .type = DBUS_TYPE_OBJECT_PATH, .string = path, .uint32 = strlen(path) })
#define DBUS_VALUE_STRING(path) ((struct dbus_value) { .type = DBUS_TYPE_STRING, .string = path, .uint32 = strlen(path) })
#define DBUS_VALUE_SIGNATURE(signature) ((struct dbus_value) { .type = DBUS_TYPE_SIGNATURE, .string = signature, .uint32 = strlen(signature) })
#define DBUS_VALUE_VARIANT(signature) ((struct dbus_value) { .type = DBUS_TYPE_VARIANT, .string = signature, .uint32 = strlen(signature) })

#define DBUS_INIT_BOOLEAN ((struct dbus_value) { .type = DBUS_TYPE_BOOLEAN })
#define DBUS_INIT_BYTE ((struct dbus_value) { .type = DBUS_TYPE_BYTE })
#define DBUS_INIT_UINT16 ((struct dbus_value) { .type = DBUS_TYPE_UINT16 })
#define DBUS_INIT_INT16 ((struct dbus_value) { .type = DBUS_TYPE_INT16 })
#define DBUS_INIT_UINT32 ((struct dbus_value) { .type = DBUS_TYPE_UINT32 })
#define DBUS_INIT_INT32 ((struct dbus_value) { .type = DBUS_TYPE_INT32 })
#define DBUS_INIT_UINT64 ((struct dbus_value) { .type = DBUS_TYPE_UINT64 })
#define DBUS_INIT_INT64 ((struct dbus_value) { .type = DBUS_TYPE_INT64 })
#define DBUS_INIT_DOUBLE ((struct dbus_value) { .type = DBUS_TYPE_DOUBLE })
#define DBUS_INIT_PATH ((struct dbus_value) { .type = DBUS_TYPE_OBJECT_PATH })
#define DBUS_INIT_STRING ((struct dbus_value) { .type = DBUS_TYPE_STRING })
#define DBUS_INIT_VARIANT ((struct dbus_value) { .type = DBUS_TYPE_VARIANT })
#define DBUS_INIT_STRUCT ((struct dbus_value) { .type = DBUS_TYPE_STRUCT })
#define DBUS_INIT_ARRAY ((struct dbus_value) { .type = DBUS_TYPE_ARRAY })

#endif // __DBUS_H

#ifdef DBUS_IMPLEMENTATION

#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/un.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>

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

const enum dbus_type dbus_field_code_type[] = {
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

char *dbus_match_rule_label[] = {
    [DBUS_MATCH_RULE_TYPE] = "type",
    [DBUS_MATCH_RULE_SENDER] = "sender",
    [DBUS_MATCH_RULE_INTERFACE] = "interface",
    [DBUS_MATCH_RULE_MEMBER] = "member",
    [DBUS_MATCH_RULE_PATH] = "path",
    [DBUS_MATCH_RULE_DESTINATION] = "destination",
};

DBUSDEF uint32_t dbus_alignment(uint32_t operand, uint8_t base) {
    return (operand + (base - 1)) & ~(base - 1);
}

DBUSDEF enum dbus_status dbus_init(struct dbus *dbus, const char *path) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) return DBUS_STATUS_ERROR;

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, path);

    if (connect(fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) {
        close(fd);
        return DBUS_STATUS_ERROR;
    }

    write(fd, "\0", 1);
    write(fd, "AUTH EXTERNAL 31303030\r\n", strlen("AUTH EXTERNAL 31303030\r\n"));
    write(fd, "NEGOTIATE_UNIX_FD\r\n", strlen("NEGOTIATE_UNIX_FD\r\n"));
    write(fd, "BEGIN\r\n", strlen("BEGIN\r\n"));

    char buf[128] = {0};
    if (read(fd, buf, 128) == -1) {
        close(fd);
        return DBUS_STATUS_ERROR;
    }

    if (strncmp(buf, "OK", 2) != 0) {
        close(fd);
        return DBUS_STATUS_ERROR;
    }

    if (pthread_mutex_init(&dbus->mut, NULL) != 0) {
        close(fd);
        return DBUS_STATUS_ERROR;
    }

    dbus->fd = fd;
    return DBUS_STATUS_OK;
}

DBUSDEF void* dbus_worker(void *data) {
    struct dbus *dbus = data;

    while (true) {
        struct dbus_msg msg = {0};
        if (dbus_receive(dbus, &msg) != DBUS_STATUS_OK) {
            dbus_message_free(&msg);
            break;
        }

        switch (msg.type) {
            case DBUS_MSG_TYPE_METHOD_CALL: {
                dbus_handle_method(dbus, msg);
            } break;
            case DBUS_MSG_TYPE_METHOD_RETURN:
            case DBUS_MSG_TYPE_ERROR: {
                dbus_handle_reply(dbus, msg);
            } break;
            case DBUS_MSG_TYPE_SIGNAL: {
                dbus_handle_signal(dbus, msg);
            } break;
            default: dbus_message_free(&msg);
        }
    }

    return NULL;
}

DBUSDEF enum dbus_status dbus_handle_method(struct dbus *dbus, struct dbus_msg msg) {
    const char *member = msg.fields[DBUS_FIELD_CODE_MEMBER].string;
    const char *interface = msg.fields[DBUS_FIELD_CODE_INTERFACE].string;
    bool found = false;

    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->methods.count && !found; ++i) {
        struct dbus_method method = dbus->methods.items[i];
        if (strcmp(method.member, member) != 0) continue;
        if (strcmp(method.interface, interface) != 0) continue;

        found = true;

        struct dbus_method_ready ready = {0};
        ready.index = i;
        ready.msg = msg;
        da_push(dbus->methods.ready, ready);
    }
    pthread_mutex_unlock(&dbus->mut);

    if (!found) dbus_message_free(&msg);
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_handle_reply(struct dbus *dbus, struct dbus_msg msg) {
    uint32_t serial = msg.fields[DBUS_FIELD_CODE_REPLY_SERIAL].uint32;
    bool found = false;

    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->pendings.count && !found; ++i) {
        struct dbus_pending *pending = dbus->pendings.items[i];
        if (pending->serial == serial) {
            found = true;
            *pending->reply = msg;
            pending->completed = true;
            pthread_cond_signal(&pending->cond);
        }
    }
    if (!found) dbus_message_free(&msg);
    pthread_mutex_unlock(&dbus->mut);
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_handle_signal(struct dbus *dbus, struct dbus_msg msg) {
    uint8_t found = 0;
    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->signals.count; ++i) {
        struct dbus_signal signal = dbus->signals.items[i];
        if (strcmp(signal.sender, msg.fields[DBUS_FIELD_CODE_SENDER].string) != 0) continue;
        if (strcmp(signal.interface, msg.fields[DBUS_FIELD_CODE_INTERFACE].string) != 0) continue;
        if (strcmp(signal.member, msg.fields[DBUS_FIELD_CODE_MEMBER].string) != 0) continue;

        found = 1;

        struct dbus_signal_received received = {0};
        received.msg = msg;
        received.signal_index = i;
        da_push(dbus->signals_ready, received);

        break;
    }

    if (found == 0) dbus_message_free(&msg);
    pthread_mutex_unlock(&dbus->mut);
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_handle_ready_methods(struct dbus *dbus) {
    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->methods.ready.count; ++i) {
        struct dbus_method_ready ready = dbus->methods.ready.items[i];
        struct dbus_method method = dbus->methods.items[ready.index];
        struct dbus_method_data data = {
            .dbus = dbus,
            .msg = ready.msg,
            .data = method.data
        };
        pthread_mutex_unlock(&dbus->mut);
        method.handler(&data);
        pthread_mutex_lock(&dbus->mut);
        dbus_message_free(&ready.msg);
    }
    dbus->methods.ready.count = 0;
    pthread_mutex_unlock(&dbus->mut);
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_handle_ready_signals(struct dbus *dbus) {
    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->signals_ready.count; ++i) {
        struct dbus_signal_received received = dbus->signals_ready.items[i];
        struct dbus_signal signal = dbus->signals.items[received.signal_index];
        struct dbus_signal_data data = {
            .dbus = dbus,
            .msg = received.msg,
            .data = signal.data
        };
        pthread_mutex_unlock(&dbus->mut);
        signal.handler(&data);
        pthread_mutex_lock(&dbus->mut);
        dbus_message_free(&received.msg);
    }
    dbus->signals_ready.count = 0;
    pthread_mutex_unlock(&dbus->mut);
    return DBUS_STATUS_OK;
}

DBUSDEF inline void dbus_serial_next(struct dbus *dbus, uint32_t *serial) {
    *serial = ++dbus->serial;
}

DBUSDEF inline enum dbus_status dbus_type_get_size(enum dbus_type type, uint32_t *bytes) {
    *bytes = dbus_type_size[type];
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_value_get_size(struct dbus_value value, uint32_t *bytes) {
    if (dbus_type_get_size(value.type, bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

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

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_value_marshal(struct dbus_value value, struct dbus_buffer *buf) {
    if (value.type == DBUS_TYPE_INVALID) return DBUS_STATUS_ERROR;

    uint32_t bytes = 0;
    if (dbus_value_get_size(value, &bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    uint32_t alignment = dbus_alignment(buf->count, dbus_type_alignment[value.type]);
    if (alignment + bytes > buf->capacity) return DBUS_STATUS_ERROR;
    buf->count = alignment;

    switch (value.type) {
        case DBUS_TYPE_BYTE: {
            *(uint8_t*)(buf->data + buf->count) = value.uint8;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_BOOLEAN: {
            *(uint32_t*)(buf->data + buf->count) = value.uint32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT16: {
            *(int16_t*)(buf->data + buf->count) = value.uint16;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT16: {
            *(uint16_t*)(buf->data + buf->count) = value.int16;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT32: {
            *(uint32_t*)(buf->data + buf->count) = value.uint32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT32: {
            *(int32_t*)(buf->data + buf->count) = value.int32;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_UINT64: {
            *(uint64_t*)(buf->data + buf->count) = value.uint64;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_INT64: {
            *(int64_t*)(buf->data + buf->count) = value.int64;
            buf->count += bytes;
        } break;
        case DBUS_TYPE_DOUBLE: {
            *(double*)(buf->data + buf->count) = value._double;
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

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_value_unmarshal(struct dbus_value *value, struct dbus_buffer *buf) {
    if (value->type == DBUS_TYPE_INVALID) return DBUS_STATUS_ERROR;

    uint32_t bytes = 0;
    if (dbus_type_get_size(value->type, &bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    uint32_t alignment = dbus_alignment(buf->count, dbus_type_alignment[value->type]);
    if (alignment + bytes > buf->capacity) {
        value->type = DBUS_TYPE_INVALID;
        return DBUS_STATUS_ERROR;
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
            value->string = buf->data + buf->count;
            buf->count += value->uint32 + 1;
        } break;
        case DBUS_TYPE_SIGNATURE:
        case DBUS_TYPE_VARIANT: {
            value->uint8 = *(uint8_t*)(buf->data + buf->count);
            buf->count += bytes;
            value->string = buf->data + buf->count;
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

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_value_unmarshal_skip(enum dbus_type type, struct dbus_buffer *buf) {
    if (type == DBUS_TYPE_INVALID) return DBUS_STATUS_ERROR;

    uint32_t bytes = 0;
    if (dbus_type_get_size(type, &bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    uint32_t alignment = dbus_alignment(buf->count, dbus_type_alignment[type]);
    if (alignment + bytes > buf->capacity) return DBUS_STATUS_ERROR;
    buf->count = alignment;

    switch (type) {
        case DBUS_TYPE_BYTE:
        case DBUS_TYPE_BOOLEAN:
        case DBUS_TYPE_UINT16:
        case DBUS_TYPE_INT16:
        case DBUS_TYPE_UINT32:
        case DBUS_TYPE_INT32:
        case DBUS_TYPE_UINT64:
        case DBUS_TYPE_INT64:
        case DBUS_TYPE_DOUBLE:
        case DBUS_TYPE_UNIX_FD: {
            buf->count += bytes;
            break;
        }

        case DBUS_TYPE_STRING:
        case DBUS_TYPE_OBJECT_PATH: {
            uint32_t length = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes + length + 1;
        } break;
        case DBUS_TYPE_SIGNATURE:
        case DBUS_TYPE_VARIANT: {
            uint8_t length = *(uint8_t*)(buf->data + buf->count);
            buf->count += bytes + length + 1;
        } break;
        case DBUS_TYPE_ARRAY: {
            uint32_t length = *(uint32_t*)(buf->data + buf->count);
            buf->count += bytes + length;
        } break;
        case DBUS_TYPE_STRUCT:
        case DBUS_TYPE_DICT_ENTRY: {
            buf->count = dbus_alignment(buf->count, 8);
        } break;
        default: break;
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_fields_get_size(struct dbus_msg msg, uint32_t *bytes) {
    for (uint32_t i = 0; i < DBUS_FIELD_CODE_TOTAL; ++i) {
        struct dbus_value value = msg.fields[i];
        if (value.type == DBUS_TYPE_INVALID) continue;

        uint32_t value_bytes = 0;
        if (dbus_value_get_size(value, &value_bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

        *bytes = dbus_alignment(*bytes, dbus_type_alignment[DBUS_TYPE_STRUCT]);
        *bytes += dbus_type_size[DBUS_TYPE_BYTE];
        *bytes += dbus_type_size[DBUS_TYPE_VARIANT] + 2;
        *bytes += value_bytes;
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_body_get_size(struct dbus_msg msg, uint32_t *bytes) {
    for (uint32_t i = 0; i < msg.body.count; ++i) {
        struct dbus_value value = msg.body.items[i];
        if (value.type == DBUS_TYPE_INVALID) continue;

        uint32_t value_bytes = 0;
        if (dbus_value_get_size(value, &value_bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

        uint32_t alignment = dbus_type_alignment[value.type];
        *bytes = dbus_alignment(*bytes, alignment) + value_bytes;
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_marshal(struct dbus_msg msg, struct dbus_buffer *buf) {
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.endian), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.type), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.flags), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_BYTE(msg.version), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.body_bytes), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.serial), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_marshal(DBUS_VALUE_UINT32(msg.fields_bytes), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    for (uint32_t i = 0; i < DBUS_FIELD_CODE_TOTAL; ++i) {
        struct dbus_value value = msg.fields[i];
        if (value.type == DBUS_TYPE_INVALID) continue;

        char *sig = (char*) dbus_type_signature[value.type];

        if (dbus_value_marshal(DBUS_INIT_STRUCT, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        if (dbus_value_marshal(DBUS_VALUE_BYTE(i), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        if (dbus_value_marshal(DBUS_VALUE_VARIANT(sig), buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        if (dbus_value_marshal(value, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    }

    buf->count = dbus_alignment(buf->count, 8);

    for (uint32_t i = 0; i < msg.body.count; ++i) {
        struct dbus_value value = msg.body.items[i];
        if (value.type == DBUS_TYPE_INVALID) continue;
        if (dbus_value_marshal(value, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_header_unmarshal(struct dbus_msg *msg, struct dbus_buffer *buf) {
    struct dbus_value endian = DBUS_INIT_BYTE;
    struct dbus_value type = DBUS_INIT_BYTE;
    struct dbus_value flags = DBUS_INIT_BYTE;
    struct dbus_value version = DBUS_INIT_BYTE;
    struct dbus_value body_bytes = DBUS_INIT_UINT32;
    struct dbus_value serial = DBUS_INIT_UINT32;
    struct dbus_value fields_bytes = DBUS_INIT_UINT32;

    if (dbus_value_unmarshal(&endian, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&type, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&flags, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&version, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&body_bytes, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&serial, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_value_unmarshal(&fields_bytes, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    msg->endian = endian.uint8;
    msg->type = type.uint8;
    msg->flags = flags.uint8;
    msg->version = version.uint8;
    msg->body_bytes = body_bytes.uint32;
    msg->serial = serial.uint32;
    msg->fields_bytes = fields_bytes.uint32;

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_fields_unmarshal(struct dbus_msg *msg, struct dbus_buffer *buf) {
    if (msg->fields_bytes == 0) return DBUS_STATUS_ERROR;
    if (buf->count + msg->fields_bytes > buf->capacity) return DBUS_STATUS_ERROR;

    uint32_t fields_end = msg->fields_bytes;

    while (buf->count < fields_end) {
        struct dbus_value code = DBUS_INIT_BYTE;
        struct dbus_value value = {0};

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRUCT, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        if (dbus_value_unmarshal(&code, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

        value.type = dbus_field_code_type[code.uint8];
        if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
        msg->fields[code.uint8] = value;
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_message_free(struct dbus_msg *msg) {
    if (msg->buf.data != NULL) {
        free(msg->buf.data);
        msg->buf.data = NULL;
    }
    if (msg->body.items != NULL) {
        free(msg->body.items);
        msg->body.items = NULL;
    }
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_send(struct dbus *dbus, struct dbus_msg msg, struct dbus_msg *reply) {
    if (dbus_message_fields_get_size(msg, &msg.fields_bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    if (dbus_message_body_get_size(msg, &msg.body_bytes) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    struct dbus_buffer buf = {0};
    buf.capacity = dbus_alignment(16 + msg.fields_bytes, 8) + msg.body_bytes;
    buf.data = malloc(buf.capacity);
    memset(buf.data, 0, buf.capacity);

    if (dbus_message_marshal(msg, &buf) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    struct dbus_pending pending = {0};
    pending.serial = msg.serial;
    pending.reply = reply;

    if (reply != NULL) {
        pthread_mutex_lock(&dbus->mut);
        da_push(dbus->pendings, &pending);
        pthread_mutex_unlock(&dbus->mut);
    }

    write(dbus->fd, buf.data, buf.count);
    free(buf.data);
    if (msg.body.items != NULL) free(msg.body.items);

    if (reply != NULL) {
        struct timespec timeout = {0};
        int retcode = 0;

        pthread_mutex_lock(&dbus->mut);
        clock_gettime(CLOCK_REALTIME, &timeout);
        timeout.tv_sec += DBUS_WAIT_REPLY_TIMEOUT_NS / DBUS_TIME_SECONDS;
        timeout.tv_nsec += DBUS_WAIT_REPLY_TIMEOUT_NS % DBUS_TIME_SECONDS;

        while (!pending.completed && retcode != ETIMEDOUT) {
            retcode = pthread_cond_timedwait(&pending.cond, &dbus->mut, &timeout);
        }

        if (retcode == ETIMEDOUT) {
            return DBUS_STATUS_ERROR;
        }

        for (uint32_t i = 0; i < dbus->pendings.count; ++i) {
            if (dbus->pendings.items[i]->serial == msg.serial) {
                dbus->pendings.items[i] = dbus->pendings.items[dbus->pendings.count - 1];
                dbus->pendings.count -= 1;
                break;
            }
        }
        pthread_mutex_unlock(&dbus->mut);
    }

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_receive(struct dbus *dbus, struct dbus_msg *msg) {
    ssize_t bytes = 0;

    char receive[16] = {0};
    struct dbus_buffer buf_header = {0};
    buf_header.capacity = 16;
    buf_header.data = receive;

    bytes = read(dbus->fd, buf_header.data, buf_header.capacity);
    if (bytes == -1) return DBUS_STATUS_ERROR;
    if (dbus_message_header_unmarshal(msg, &buf_header) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    struct dbus_buffer buf_message = {0};
    buf_message.capacity = dbus_alignment(msg->fields_bytes, 8) + msg->body_bytes;
    buf_message.data = malloc(buf_message.capacity);

    do {
        bytes = read(dbus->fd, buf_message.data, buf_message.capacity);
        if (bytes == -1) break;
        if (dbus_message_fields_unmarshal(msg, &buf_message) != DBUS_STATUS_OK) break;

        msg->buf.data = buf_message.data;
        msg->buf.count = dbus_alignment(buf_message.count, 8);
        msg->buf.capacity = buf_message.capacity;

        return DBUS_STATUS_OK;
    } while (0);

    free(buf_message.data);
    return DBUS_STATUS_ERROR;
}

// Dbus Functions Calls

DBUSDEF enum dbus_status dbus_call_hello(struct dbus *dbus) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Hello");

    struct dbus_msg reply = {0};

    do {
        if (dbus_send(dbus, msg, &reply) != DBUS_STATUS_OK) break;

        struct dbus_value name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&name, &reply.buf) != DBUS_STATUS_OK) break;

        dbus->name = strdup(name.string);
        dbus->name_length = name.uint32;

        dbus_message_free(&reply);
        return DBUS_STATUS_OK;

    } while (0);

    dbus_message_free(&reply);
    return DBUS_STATUS_ERROR;
}

DBUSDEF enum dbus_status dbus_call_list_names(struct dbus *dbus, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("ListNames");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_set_property(struct dbus *dbus, char *path, char *destination, char *interface, char *property, struct dbus_value_list value, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(path);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus.Properties");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(destination);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Set");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("ssv");

    da_push(msg.body, DBUS_VALUE_STRING(interface));
    da_push(msg.body, DBUS_VALUE_STRING(property));

    for (uint32_t i = 0; i < value.count; ++i) {
        da_push(msg.body, value.items[i]);
    }
    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_get_property(struct dbus *dbus, char *path, char *destination, char *interface, char *property, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(path);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus.Properties");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(destination);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Get");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("ss");

    da_push(msg.body, DBUS_VALUE_STRING(interface));
    da_push(msg.body, DBUS_VALUE_STRING(property));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_get_name_owner(struct dbus *dbus, char *owner, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("GetNameOwner");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("s");

    da_push(msg.body, DBUS_VALUE_STRING(owner));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;

    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_match_rule_add(struct dbus *dbus, struct dbus_match_rule rule, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("AddMatch");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("s");

    char tmp[2048] = {0};
    for (uint32_t i = 0; i < rule.count; ++i) {
        struct dbus_match_rule_field field = rule.items[i];
        strcat(tmp, dbus_match_rule_label[field.kind]);
        strcat(tmp, "='");
        strcat(tmp, field.value);
        strcat(tmp, "'");

        if (i < rule.count - 1) strcat(tmp, ",");
    }

    da_push(msg.body, DBUS_VALUE_STRING(tmp));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_match_rule_remove(struct dbus *dbus, struct dbus_match_rule rule, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("RemoveMatch");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("s");

    char tmp[2048] = {0};
    for (uint32_t i = 0; i < rule.count; ++i) {
        struct dbus_match_rule_field field = rule.items[i];
        strcat(tmp, dbus_match_rule_label[field.kind]);
        strcat(tmp, "='");
        strcat(tmp, field.value);
        strcat(tmp, "'");

        if (i < rule.count - 1) strcat(tmp, ",");
    }

    da_push(msg.body, DBUS_VALUE_STRING(tmp));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_call_signal_add(struct dbus *dbus, struct dbus_signal signal) {
    struct dbus_match_rule_field fields[] = {
        DBUS_MATCH_FIELD_TYPE("signal"),
        DBUS_MATCH_FIELD_SENDER(signal.sender),
        DBUS_MATCH_FIELD_INTERFACE(signal.interface),
        DBUS_MATCH_FIELD_MEMBER(signal.member),
    };

    struct dbus_match_rule rule = {0};
    rule.items = fields;
    rule.capacity = 4;
    rule.count = 4;

    struct dbus_msg reply = {0};
    
    do {
        if (dbus_call_match_rule_add(dbus, rule, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            if (reply.body_bytes == 0) break;

            struct dbus_value error = DBUS_INIT_STRING;
            if (dbus_value_unmarshal(&error, &reply.buf) != DBUS_STATUS_OK) break;
            fprintf(stderr, "error: match rule: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);

        pthread_mutex_lock(&dbus->mut);
        da_push(dbus->signals, signal);
        pthread_mutex_unlock(&dbus->mut);

        return DBUS_STATUS_OK;
    } while (0);

    dbus_message_free(&reply);
    return DBUS_STATUS_ERROR;
}

DBUSDEF enum dbus_status dbus_call_signal_remove(struct dbus *dbus, struct dbus_signal signal) {
    struct dbus_match_rule_field fields[] = {
        DBUS_MATCH_FIELD_TYPE("signal"),
        DBUS_MATCH_FIELD_SENDER(signal.sender),
        DBUS_MATCH_FIELD_INTERFACE(signal.interface),
        DBUS_MATCH_FIELD_MEMBER(signal.member),
    };

    struct dbus_match_rule rule = {0};
    rule.items = fields;
    rule.capacity = 4;
    rule.count = 4;

    struct dbus_msg reply = {0};

    do {
        if (dbus_call_match_rule_remove(dbus, rule, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            if (reply.body_bytes == 0) break;

            struct dbus_value error = DBUS_INIT_STRING;
            if (dbus_value_unmarshal(&error, &reply.buf) != DBUS_STATUS_OK) break;
            fprintf(stderr, "error: match rule: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);

        pthread_mutex_lock(&dbus->mut);
        for (uint32_t i = 0; i < dbus->signals.count; ++i) {
            struct dbus_signal _signal = dbus->signals.items[i];
            if (strcmp(_signal.sender, signal.sender) != 0) continue;
            if (strcmp(_signal.interface, signal.interface) != 0) continue;
            if (strcmp(_signal.member, signal.member) != 0) continue;

            dbus->signals.items[i] = dbus->signals.items[dbus->signals.count - 1];
            dbus->signals.count -= 1;
        }
        pthread_mutex_unlock(&dbus->mut);
        
        return DBUS_STATUS_OK;
    } while (0);

    dbus_message_free(&reply);
    return DBUS_STATUS_ERROR;
}

// Setup methods
DBUSDEF enum dbus_status dbus_client_method_add(struct dbus *dbus, struct dbus_method new_method) {
    bool exists = false;

    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->methods.count && !exists; ++i) {
        struct dbus_method method = dbus->methods.items[i];
        if (strcmp(method.interface, new_method.interface) != 0) continue;
        if (strcmp(method.member, new_method.member) != 0) continue;

        exists = true;
    }

    if (!exists) da_push(dbus->methods, new_method)
    pthread_mutex_unlock(&dbus->mut);

    if (exists) return DBUS_STATUS_ERROR;
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_client_method_remove(struct dbus *dbus, struct dbus_method new_method) {
    bool found = false;
    pthread_mutex_lock(&dbus->mut);
    for (uint32_t i = 0; i < dbus->methods.count && !found; ++i) {
        struct dbus_method method = dbus->methods.items[i];
        if (strcmp(method.interface, new_method.interface) != 0) continue;
        if (strcmp(method.member, new_method.member) != 0) continue;

        found = true;

        dbus->methods.items[i] = dbus->methods.items[dbus->methods.count - 1];
        dbus->methods.count -= 1;
    }
    pthread_mutex_unlock(&dbus->mut);
    return DBUS_STATUS_OK;
}

DBUSDEF enum dbus_status dbus_client_reply_error(struct dbus *dbus, uint32_t serial, char *destination, char *error_name, char *error_description) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_ERROR;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(destination);
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_ERROR_NAME] = DBUS_VALUE_STRING(error_name);
    msg.fields[DBUS_FIELD_CODE_REPLY_SERIAL] = DBUS_VALUE_UINT32(serial);
    
    if (error_description != NULL) {
        msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("s");
        da_push(msg.body, DBUS_VALUE_STRING(error_description));
    }

    if (dbus_send(dbus, msg, NULL) != DBUS_STATUS_OK) return DBUS_STATUS_ERROR;
    return DBUS_STATUS_OK;
}

static struct {
    char data[DBUS_TEMP_CAPACITY];
    size_t count;
} dbus__temp_buffer = {0};
DBUSDEF void *dbus_temp_alloc(size_t size) {
    if (dbus__temp_buffer.count + size > DBUS_TEMP_CAPACITY) return NULL;
    
    void *ptr = dbus__temp_buffer.data + dbus__temp_buffer.count;
    dbus__temp_buffer.count += size;
    return ptr;
}

DBUSDEF size_t dbus_temp_save(void) {
    return dbus__temp_buffer.count;
}

DBUSDEF void dbus_temp_rewind(size_t mark) {
    dbus__temp_buffer.count = mark;
}

DBUSDEF void *dbus_temp_vsnprintf(char *fmt, va_list ap) {
    va_list args;
    va_copy(args, ap);
    size_t bytes = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    char *str = dbus_temp_alloc(bytes + 1);
    if (str == NULL) return NULL;

    va_copy(args, ap);
    vsnprintf(str, bytes + 1, fmt, args);
    va_end(args);

    return str;
}

static dbus_log_handler *dbus__log_handler = NULL;
DBUSDEF void dbus_set_log_handler(dbus_log_handler *handler) {
    dbus__log_handler = handler;
}

DBUSDEF dbus_log_handler *dbus_get_log_handler(void) {
    return dbus__log_handler;
}

DBUSDEF void dbus_log(enum dbus_log_level level, char *fmt, ...) {
    if (dbus__log_handler == NULL) return;

    va_list args;
    va_start(args, fmt);
    dbus__log_handler(level, fmt, args);
    va_end(args);
}
#endif // DBUS_IMPLEMENTATION
