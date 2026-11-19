#ifndef __DBUS_METHODS_H
#define __DBUS_METHODS_H

#include "dbus-common.h"

#include <stdint.h>

DBUS_String_List dbus_call_list_names(DBUS *dbus);

#if defined(DBUS_IMPLEMENTATION)
DBUS_String_List dbus_call_list_names(DBUS *dbus) {
    DBUS_String_List names = {0};

    DBUS_Msg msg = {0};
    msg.header.endianness = DBUS_ENDIAN_LITTLE;
    msg.header.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.header.version = DBUS_PROTOCOL_VERSION;
    msg.header.serial = DBUS_get_serial();

    DBUS_Msg_Field fields[] = {
        DBUS_FIELD_PATH("/org/freedesktop/DBus"),
        DBUS_FIELD_MEMBER("ListNames"),
        DBUS_FIELD_INTERFACE("org.freedesktop.DBus"),
        DBUS_FIELD_DESTINATION("org.freedesktop.DBus"),
        DBUS_FIELD_SENDER(dbus->name.data)
    };

    msg.fields.items = (DBUS_Msg_Field*) &fields;
    msg.fields.count = ARRAY_LEN(fields);
    msg.fields.capacity = msg.fields.count;

    if (!DBUS_msg_send(dbus, msg)) goto failed;

    for (;;) {
        DBUS_Msg reply = {0};

        if (!DBUS_wait(dbus, 1000 * 24)) goto failed;
        if (!DBUS_msg_recv(dbus, &reply)) goto failed;

        uint32_t reply_serial = 0;
        for (uint8_t i = 0; i < reply.fields.count; ++i) {
            DBUS_Msg_Field field = reply.fields.items[i];
            if (field.code == DBUS_MSG_FIELD_CODE_REPLY_SERIAL) {
                reply_serial = field.value.uint32;
                break;
            }
        }

        if (reply_serial != msg.header.serial) continue;

        size_t idx = 0;
        ssize_t offset = 0;

        DBUS_Type_Value length = {0};
        length.type = DBUS_TYPE_UINT32;
        length.endian = DBUS_ENDIAN_LITTLE;

        offset = DBUS_parse_type_value(dbus, &length, reply.body);
        if (offset == -1) {
            fprintf(stderr, "error: failed to read array length\n");
            goto failed;
        }
        idx += offset;

        while (idx < length.uint32 - 4) {
            DBUS_Type_Value name = {0};
            name.type = DBUS_TYPE_STRING;
            name.endian = DBUS_ENDIAN_LITTLE;

            offset = DBUS_parse_type_value(dbus, &name, reply.body + idx);
            if (offset == -1) {
                fprintf(stderr, "error: failed to read array length\n");
                goto failed;
            }
            idx = DBUS_alignment(idx + offset, 4);

            da_push(&names, ((DBUS_String) {
                .data = strdup(name.string),
                .length = name.length
            }));
        }

        break;
    }

    return names;

failed:
    for (size_t i = 0; i < names.count; ++i) free(names.items[i].data);
    names.count = 0;
    return names;
}
#endif

#endif
