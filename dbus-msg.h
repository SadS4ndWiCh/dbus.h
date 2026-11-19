#ifndef __DBUS_MSG_H
#define __DBUS_MSG_H

#include <stdint.h>
#include <string.h>

const size_t DBUS_MSG_MAX_SIZE = 1024 * 1024 * 128;

// In 'DBUS_Type_Value', only the 'type' and 'endian' is required
typedef struct {
    DBUS_Type type;
    DBUS_Endian endian;
    uint32_t length;
    char *string;
    union {
        uint8_t byte;
        int16_t int16;
        uint16_t uint16;
        int32_t int32;
        uint32_t uint32;
        int64_t int64;
        uint64_t uint64;
        double _double;
    };
} DBUS_Type_Value;

typedef struct {
    DBUS_Msg_Field_Code code;
    DBUS_Type_Value value;
} DBUS_Msg_Field;

typedef struct {
    DBUS_Msg_Field *items;
    size_t count;
    size_t capacity;
} DBUS_Msg_Fields;

typedef struct {
    DBUS_Type_Value *items;
    size_t count;
    size_t capacity;
} DBUS_Msg_Body;

typedef struct {
    uint8_t endianness;
    DBUS_Msg_Type type;
    DBUS_Msg_Flag flags;
    uint8_t version;
    uint32_t length;
    uint32_t serial;
} DBUS_Msg_Header;

typedef struct {
    DBUS_Msg_Header header;
    DBUS_Msg_Fields fields;
    // DBUS_Msg_Body body;
    char *body;
} DBUS_Msg;

#define DBUS_FIELD_PATH(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_PATH,       \
        .value = ((DBUS_Type_Value) {           \
            .type = DBUS_TYPE_OBJECT_PATH,      \
            .string = val,                      \
            .length = strlen(val)               \
        })                                      \
    })

#define DBUS_FIELD_INTERFACE(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_INTERFACE,       \
        .value = ((DBUS_Type_Value) {                \
            .type = DBUS_TYPE_STRING,                \
            .string = val,                           \
            .length = strlen(val)                    \
        })                                           \
    })

#define DBUS_FIELD_DESTINATION(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_DESTINATION,       \
        .value = ((DBUS_Type_Value) {                  \
            .type = DBUS_TYPE_STRING,                  \
            .string = val,                             \
            .length = strlen(val)                      \
        })                                             \
    })

#define DBUS_FIELD_MEMBER(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_MEMBER,       \
        .value = ((DBUS_Type_Value) {             \
            .type = DBUS_TYPE_STRING,             \
            .string = val,                        \
            .length = strlen(val)                 \
        })                                        \
    })

#define DBUS_FIELD_SENDER(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_SENDER,       \
        .value = ((DBUS_Type_Value) {             \
            .type = DBUS_TYPE_STRING,             \
            .string = val,                        \
            .length = strlen(val)                 \
        })                                        \
    })

#define DBUS_FIELD_SIGNATURE(val) ((DBUS_Msg_Field) { \
        .code = DBUS_MSG_FIELD_CODE_SIGNATURE,       \
        .value = ((DBUS_Type_Value) {                \
            .type = DBUS_TYPE_SIGNATURE,             \
            .string = val,                           \
            .length = strlen(val)                    \
        })                                           \
    })

#endif
