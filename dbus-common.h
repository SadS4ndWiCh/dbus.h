#ifndef __DBUS_COMMON_H
#define __DBUS_COMMON_H

#include <stdint.h>
#include <stdlib.h>

#include "dbus-protocol.h"
#include "dbus-msg.h"
#include "dbus-str.h"
#include "dbus-mem.h"

typedef struct {
    DBUS_Arena arena;
    DBUS_String name;
    int fd;
} DBUS;

// General
bool DBUS_init(DBUS *dbus);
bool DBUS_close(DBUS *dbus);
uint32_t DBUS_get_serial();

DBUS_Type DBUS_GetTypeOfSignature(char sig);
// General end

// Primitives 
ssize_t DBUS_sendmsg(DBUS *dbus, char *buf, size_t len);
ssize_t DBUS_recvmsg(DBUS *dbus, char *buf, size_t len);
bool DBUS_wait(DBUS *dbus, uint32_t timeout);
// Primities end

// Auth
bool DBUS_auth(DBUS *dbus);
bool DBUS_hello(DBUS *dbus);
// Auth end

// Protocol
ssize_t DBUS_parse_field(DBUS *dbus, DBUS_Msg_Field *field, char *buf);
ssize_t DBUS_parse_type_value(DBUS *dbus, DBUS_Type_Value *value, char *buf);
ssize_t DBUS_marshal_type_value(DBUS *dbus, DBUS_Type_Value *value, char *buf);
bool DBUS_msg_recv(DBUS *dbus, DBUS_Msg *msg);
bool DBUS_msg_send(DBUS *dbus, DBUS_Msg msg);
// Protocol end

#if !defined(da_push)
#define da_push(arr, item) \
    do { \
        if ((arr)->count >= (arr)->capacity) { \
            (arr)->capacity = (arr)->capacity * 2 + 1; \
            (arr)->items = realloc((arr)->items, (arr)->capacity * sizeof(item)); \
        } \
        (arr)->items[(arr)->count++] = item; \
    } while(0);
#endif

#if !defined(ARRAY_LEN)
#define ARRAY_LEN(arr) (sizeof(arr) / sizeof(arr[0]))
#endif

#endif
