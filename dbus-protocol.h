#ifndef __DBUS_PROTOCOL_H
#define __DBUS_PROTOCOL_H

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
    DBUS_TYPE_TOTAL_COUNT
} DBUS_Type;

const char DBUS_SignatureOfType[] = {
    [DBUS_TYPE_INVALID]     = ' ',
    [DBUS_TYPE_BYTE]        = 'y',
    [DBUS_TYPE_BOOLEAN]     = 'b',
    [DBUS_TYPE_INT16]       = 'n',
    [DBUS_TYPE_UINT16]      = 'q',
    [DBUS_TYPE_INT32]       = 'i',
    [DBUS_TYPE_UINT32]      = 'u',
    [DBUS_TYPE_INT64]       = 'x',
    [DBUS_TYPE_UINT64]      = 't',
    [DBUS_TYPE_DOUBLE]      = 'd',
    [DBUS_TYPE_STRING]      = 's',
    [DBUS_TYPE_OBJECT_PATH] = 'o',
    [DBUS_TYPE_SIGNATURE]   = 'g',
    [DBUS_TYPE_ARRAY]       = 'a',
    [DBUS_TYPE_STRUCT]      = 'r', // 'r' must be implementation only and shown as '(' and ')'
    [DBUS_TYPE_VARIANT]     = 'v',
    [DBUS_TYPE_DICT_ENTRY]  = 'e', // 'e' must be implementation only and shown as '{' and '}'
    [DBUS_TYPE_UNIX_FD]     = 'h'
};

const char * DBUS_TypeLabel[] = {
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

const unsigned char DBUS_TypeAlignment[] = {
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

typedef enum {
    DBUS_MSG_TYPE_INVALID,
    DBUS_MSG_TYPE_METHOD_CALL,
    DBUS_MSG_TYPE_METHOD_RETURN,
    DBUS_MSG_TYPE_ERROR,
    DBUS_MSG_TYPE_SIGNAL,
    DBUS_MSG_TYPE_TOTAL
} DBUS_Msg_Type;

const char * DBUS_MsgTypeLabel[] = {
    [DBUS_MSG_TYPE_INVALID]       = "<invalid>",
    [DBUS_MSG_TYPE_METHOD_CALL]   = "<method-call>",
    [DBUS_MSG_TYPE_METHOD_RETURN] = "<method-return>",
    [DBUS_MSG_TYPE_ERROR]         = "<error>",
    [DBUS_MSG_TYPE_SIGNAL]        = "<signal>",
};

typedef enum {
   DBUS_MSG_FLAG_NO_REPLY_EXPECTED               = 0x1,
   DBUS_MSG_FLAG_NO_AUTO_START                   = 0x2,
   DBUS_MSG_FLAG_ALLOW_INTERACTIVE_AUTHORIZATION = 0x4 
} DBUS_Msg_Flag;

typedef enum {
    DBUS_MSG_FIELD_CODE_INVALID      = 0,
    DBUS_MSG_FIELD_CODE_PATH         = 1,
    DBUS_MSG_FIELD_CODE_INTERFACE    = 2,
    DBUS_MSG_FIELD_CODE_MEMBER       = 3,
    DBUS_MSG_FIELD_CODE_ERROR_NAME   = 4,
    DBUS_MSG_FIELD_CODE_REPLY_SERIAL = 5,
    DBUS_MSG_FIELD_CODE_DESTINATION  = 6,
    DBUS_MSG_FIELD_CODE_SENDER       = 7,
    DBUS_MSG_FIELD_CODE_SIGNATURE    = 8,
    DBUS_MSG_FIELD_CODE_UNIX_FD      = 9,
    DBUS_MSG_FIELD_CODE_TOTAL
} DBUS_Msg_Field_Code;

const char * DBUS_MsgFieldCodeLabel[] = {
    [DBUS_MSG_FIELD_CODE_INVALID]      = "<invalid>",
    [DBUS_MSG_FIELD_CODE_PATH]         = "<path>",
    [DBUS_MSG_FIELD_CODE_INTERFACE]    = "<interface>",
    [DBUS_MSG_FIELD_CODE_MEMBER]       = "<member>",
    [DBUS_MSG_FIELD_CODE_ERROR_NAME]   = "<error-name>",
    [DBUS_MSG_FIELD_CODE_REPLY_SERIAL] = "<reply-serial>",
    [DBUS_MSG_FIELD_CODE_DESTINATION]  = "<destination>",
    [DBUS_MSG_FIELD_CODE_SENDER]       = "<sender>",
    [DBUS_MSG_FIELD_CODE_SIGNATURE]    = "<signature>",
    [DBUS_MSG_FIELD_CODE_UNIX_FD]      = "<unix-fd>",
};

const DBUS_Type DBUS_MsgFieldCodeType[] = {
    [DBUS_MSG_FIELD_CODE_INVALID]      = DBUS_TYPE_INVALID,
    [DBUS_MSG_FIELD_CODE_PATH]         = DBUS_TYPE_OBJECT_PATH,
    [DBUS_MSG_FIELD_CODE_INTERFACE]    = DBUS_TYPE_STRING,
    [DBUS_MSG_FIELD_CODE_MEMBER]       = DBUS_TYPE_STRING,
    [DBUS_MSG_FIELD_CODE_ERROR_NAME]   = DBUS_TYPE_STRING,
    [DBUS_MSG_FIELD_CODE_REPLY_SERIAL] = DBUS_TYPE_UINT32,
    [DBUS_MSG_FIELD_CODE_DESTINATION]  = DBUS_TYPE_STRING,
    [DBUS_MSG_FIELD_CODE_SENDER]       = DBUS_TYPE_STRING,
    [DBUS_MSG_FIELD_CODE_SIGNATURE]    = DBUS_TYPE_SIGNATURE,
    [DBUS_MSG_FIELD_CODE_UNIX_FD]      = DBUS_TYPE_UINT32,
};

#endif
