#ifndef __MPRIS_H
#define __MPRIS_H

const char *MPRIS_PREFIX = "org.mpris.MediaPlayer2";

typedef enum {
    MPRIS_ACTION_NEXT,
    MPRIS_ACTION_PREV,
    MPRIS_ACTION_PLAY,
    MPRIS_ACTION_PAUSE,
    MPRIS_ACTION_STOP,
    MPRIS_ACTION_TOGGLE,
    MPRIS_ACTION_TOTAL,
} MPRIS_Action;

char *MPRIS_ActionLabel[] = {
    [MPRIS_ACTION_NEXT]   = "Next",
    [MPRIS_ACTION_PREV]   = "Previous",
    [MPRIS_ACTION_PLAY]   = "Play",
    [MPRIS_ACTION_PAUSE]  = "Pause",
    [MPRIS_ACTION_STOP]   = "Stop",
    [MPRIS_ACTION_TOGGLE] = "PlayPause",
};

void mpris_call_action(DBUS *dbus, MPRIS_Action action);

DBUS_String mpris_property_status(DBUS *dbus, char *player);

#if defined(MPRIS_IMPLEMENTATION)
DBUS_String_List mpris_get_players(DBUS *dbus) {
    DBUS_String_List names = dbus_call_list_names(dbus);
    for (size_t i = 0; i < names.count;) {
        DBUS_String name = names.items[i];
        if (strncasecmp(MPRIS_PREFIX, name.data, strlen(MPRIS_PREFIX)) != 0) {
            free(name.data);
            names.items[i] = names.items[--names.count];
            continue;
        }

       ++i; 
    }
    
    return names;
}

void mpris_call_action(DBUS *dbus, MPRIS_Action action) {
    char *method = MPRIS_ActionLabel[action];

    DBUS_String_List names = mpris_get_players(dbus);
    for (size_t i = 0; i < names.count; ++i) {
        DBUS_String name = names.items[i];

        DBUS_Msg msg = {0};
        msg.header.endianness = DBUS_ENDIAN_LITTLE;
        msg.header.type = DBUS_MSG_TYPE_METHOD_CALL;
        msg.header.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
        msg.header.version = DBUS_PROTOCOL_VERSION;
        msg.header.serial = DBUS_get_serial();

        DBUS_Msg_Field fields[] = {
            DBUS_FIELD_PATH("/org/mpris/MediaPlayer2"),
            DBUS_FIELD_INTERFACE("org.mpris.MediaPlayer2.Player"),
            DBUS_FIELD_DESTINATION(name.data),
            DBUS_FIELD_MEMBER(method),
            DBUS_FIELD_SENDER(dbus->name.data)
        };

        msg.fields.items = (DBUS_Msg_Field*) &fields;
        msg.fields.count = ARRAY_LEN(fields);
        msg.fields.capacity = msg.fields.count;

        DBUS_msg_send(dbus, msg);

        free(name.data);
    }
}

DBUS_String mpris_property_status(DBUS *dbus, char *player) {
    DBUS_String status = {0};

    DBUS_String buf = DBUS_call_get_property(
        dbus,
        "/org/mpris/MediaPlayer2",
        player,
        "org.mpris.MediaPlayer2.Player",
        "PlaybackStatus"
    );
    if (buf.length == 0) goto failed;

    DBUS_Type_Value sig = {0};
    sig.type = DBUS_TYPE_VARIANT;
    sig.endian = DBUS_ENDIAN_LITTLE;

    ssize_t offset = 0;
    offset = DBUS_parse_type_value(dbus, &sig, buf.data);
    if (offset == -1) goto failed;
    if (strcmp(sig.string, "s") == 0) goto failed;

    DBUS_Type_Value property = {0};
    property.type = DBUS_TYPE_STRING;
    property.endian = DBUS_ENDIAN_LITTLE;

    offset = DBUS_alignment(offset, DBUS_TypeAlignment[DBUS_TYPE_UINT32]);
    if (DBUS_parse_type_value(dbus, &property, buf.data + offset) == -1) goto failed;

    status.data = property.string;
    status.length = property.length;

failed:
    free(buf.data);
    return status;
}
#endif

#endif
