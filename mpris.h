#ifndef __MPRIS_H
#define __MPRIS_H

#include "dbus.h"

#ifndef MPRISDEF
#ifdef MPRIS_STATIC
#define MPRISDEF static
#else
#define MPRISDEF extern
#endif
#endif

enum mpris_metadata_field {
    MPRIS_METADATA_TRACK_ID      = 0x1 << 0,
    MPRIS_METADATA_TITLE         = 0x1 << 1,
    MPRIS_METADATA_URL           = 0x1 << 2,
    MPRIS_METADATA_ALBUM         = 0x1 << 3,
    MPRIS_METADATA_ART_URL       = 0x1 << 4,
    MPRIS_METADATA_ARTIST        = 0x1 << 5,
    MPRIS_METADATA_ALBUM_ARTISTS = 0x1 << 6,
    MPRIS_METADATA_GENRES        = 0x1 << 7,
    MPRIS_METADATA_LENGTH        = 0x1 << 8,
    MPRIS_METADATA_TRACK_NUMBER  = 0x1 << 9,
    MPRIS_METADATA_USE_COUNT     = 0x1 << 10,
    MPRIS_METADATA_USER_RATING   = 0x1 << 11,
    MPRIS_METADATA_AUDIO_BPM     = 0x1 << 12,
};

typedef uint16_t mpris_metadata_bitset_t;

struct mpris_metadata {
    char *track_id;
    char *title;
    char *url;
    char *album;
    char *art_url;
    struct dbus_string_array artist;
    struct dbus_string_array album_artists;
    struct dbus_string_array genres;
    uint64_t length;
    uint32_t track_number;
    uint32_t use_count;
    uint32_t user_rating;
    uint32_t audio_bpm;
};

enum mpris_playback_status {
    MPRIS_PLAYBACK_STATUS_UNKNOWN,
    MPRIS_PLAYBACK_STATUS_PLAYING,
    MPRIS_PLAYBACK_STATUS_PAUSED,
    MPRIS_PLAYBACK_STATUS_STOPPED
};

enum mpris_loop_status {
    MPRIS_LOOP_STATUS_UNKNOWN,
    MPRIS_LOOP_STATUS_NONE,
    MPRIS_LOOP_STATUS_TRACK,
    MPRIS_LOOP_STATUS_PLAYLIST,
};

enum mpris_permission {
    MPRIS_PERMISSION_NEXT,
    MPRIS_PERMISSION_PREV,
    MPRIS_PERMISSION_PLAY,
    MPRIS_PERMISSION_PAUSE,
    MPRIS_PERMISSION_SEEK,
    MPRIS_PERMISSION_CONTROL,
    MPRIS_PERMISSION_TOTAL,
};

enum mpris_method {
    MPRIS_METHOD_NEXT,
    MPRIS_METHOD_PREV,
    MPRIS_METHOD_PAUSE,
    MPRIS_METHOD_PLAYPAUSE,
    MPRIS_METHOD_STOP,
    MPRIS_METHOD_PLAY,
    MPRIS_METHOD_SEEK,
    MPRIS_METHOD_SETPOSITION,
    MPRIS_METHOD_OPENURI,
    MPRIS_METHOD_TOTAL
};

MPRISDEF int mpris_player_all(struct dbus *dbus, struct dbus_string_array *list);

// MPRIS Methods
MPRISDEF int mpris_player_next(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_previous(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_pause(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_playpause(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_stop(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_play(struct dbus *dbus, char *player, struct dbus_msg *reply);
MPRISDEF int mpris_player_seek(struct dbus *dbus, char *player, int64_t offset, struct dbus_msg *reply);
MPRISDEF int mpris_player_set_position(struct dbus *dbus, char *player, char *track_id, int64_t position, struct dbus_msg *reply);
MPRISDEF int mpris_player_open_uri(struct dbus *dbus, char *player, char *uri, struct dbus_msg *reply);

// MPRIS Properties Getters
MPRISDEF int mpris_player_playing(struct dbus *dbus, char *player);
MPRISDEF int mpris_player_metadata(struct dbus *dbus, char *player, mpris_metadata_bitset_t fields, struct mpris_metadata *data);
MPRISDEF int mpris_player_playback_status(struct dbus *dbus, char *player, enum mpris_playback_status *status);
MPRISDEF int mpris_player_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status *status);
MPRISDEF int mpris_player_position(struct dbus *dbus, char *player, uint64_t *position);
MPRISDEF int mpris_player_volume(struct dbus *dbus, char *player, double *volume);
MPRISDEF int mpris_player_rate(struct dbus *dbus, char *player, double *rate);
MPRISDEF int mpris_player_shuffle(struct dbus *dbus, char *player, bool *shuffle);
MPRISDEF int mpris_player_minimum_rate(struct dbus *dbus, char *player, double *min);
MPRISDEF int mpris_player_maximum_rate(struct dbus *dbus, char *player, double *max);
MPRISDEF int mpris_player_can(struct dbus *dbus, char *player, enum mpris_permission permission, bool *can);

// MPRIS Properties Setters
MPRISDEF int mpris_player_set_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status status);
MPRISDEF int mpris_player_set_volume(struct dbus *dbus, char *player, double volume);
MPRISDEF int mpris_player_set_rate(struct dbus *dbus, char *player, double rate);
MPRISDEF int mpris_player_set_shuffle(struct dbus *dbus, char *player, bool shuffle);

// MPRIS Helpers
MPRISDEF int mpris_consume_string_array(struct dbus_string_array *arr, struct dbus_buffer *buf);
MPRISDEF int mpris_consume_string_array_with_prefix(char *prefix, struct dbus_string_array *arr, struct dbus_buffer *buf);
MPRISDEF int mpris_metadata_parse_field(struct dbus_buffer *buf, mpris_metadata_bitset_t fields, struct mpris_metadata *data);
MPRISDEF int mpris_metadata_parse_fields(struct dbus_buffer *buf, mpris_metadata_bitset_t fields, struct mpris_metadata *data);
MPRISDEF int mpris_playback_status_from_string(char *string, enum mpris_playback_status *status);
MPRISDEF int mpris_loop_status_from_string(char *string, enum mpris_loop_status *status);
#endif // __MPRIS_H

#ifdef MPRIS_IMPLEMENTATION
char *mpris_permission_label[] = {
    [MPRIS_PERMISSION_NEXT]    = "CanGoNext",
    [MPRIS_PERMISSION_PREV]    = "CanGoPrev",
    [MPRIS_PERMISSION_PLAY]    = "CanPlay",
    [MPRIS_PERMISSION_PAUSE]   = "CanPause",
    [MPRIS_PERMISSION_SEEK]    = "CanSeek",
    [MPRIS_PERMISSION_CONTROL] = "CanSeek",
};

char *mpris_loop_status_label[] = {
    [MPRIS_LOOP_STATUS_NONE]     = "None",
    [MPRIS_LOOP_STATUS_TRACK]    = "Track",
    [MPRIS_LOOP_STATUS_PLAYLIST] = "Playlist",
};

char *mpris_method_label[] = {
    [MPRIS_METHOD_NEXT]        = "Next",
    [MPRIS_METHOD_PREV]        = "Previous",
    [MPRIS_METHOD_PAUSE]       = "Pause",
    [MPRIS_METHOD_PLAYPAUSE]   = "PlayPause",
    [MPRIS_METHOD_STOP]        = "Stop",
    [MPRIS_METHOD_PLAY]        = "Play",
    [MPRIS_METHOD_SEEK]        = "Seek",
    [MPRIS_METHOD_SETPOSITION] = "SetPosition",
    [MPRIS_METHOD_OPENURI]     = "OpenUri",
};

char *MPRIS_PREFIX = "org.mpris.MediaPlayer2";
char *MPRIS_PATH = "/org/mpris/MediaPlayer2";
char *MPRIS_INTERFACE_DEFAULT = "org.mpris.MediaPlayer2";
char *MPRIS_INTERFACE_PLAYER = "org.mpris.MediaPlayer2.Player";
char *MPRIS_INTERFACE_TRACKLIST = "org.mpris.MediaPlayer2.TrackList";
char *MPRIS_INTERFACE_PLAYLISTS = "org.mpris.MediaPlayer2.Playlists";

MPRISDEF int mpris_consume_string_array(struct dbus_string_array *arr, struct dbus_buffer *buf) {
    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, buf) != DBUS_STATUS_OK) return -1;

    uint32_t end = buf->count + array.uint32;
    while (buf->count < end) {
        struct dbus_value string = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&string, buf) != DBUS_STATUS_OK) return -1;
        da_push(*arr, strdup(string.string));
    }

    return 0;
}

MPRISDEF int mpris_consume_string_array_with_prefix(char *prefix, struct dbus_string_array *arr, struct dbus_buffer *buf) {
    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, buf) != DBUS_STATUS_OK) return -1;

    size_t prefix_len = strlen(prefix);
    uint32_t end = buf->count + array.uint32;
    while (buf->count < end) {
        struct dbus_value string = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&string, buf) != DBUS_STATUS_OK) return -1;
        if (strncmp(prefix, string.string, prefix_len) == 0) {
            da_push(*arr, strdup(string.string));
        }
    }

    return 0;
}

MPRISDEF int mpris_player_next(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Next");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_previous(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Previous");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_pause(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Pause");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_playpause(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("PlayPause");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_stop(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Stop");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_play(struct dbus *dbus, char *player, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Play");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_seek(struct dbus *dbus, char *player, int64_t offset, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Seek");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("x");

    da_push(msg.body, DBUS_VALUE_INT64(offset));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_set_position(struct dbus *dbus, char *player, char *track_id, int64_t position, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("SetPosition");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("ox");

    da_push(msg.body, DBUS_VALUE_PATH(track_id));
    da_push(msg.body, DBUS_VALUE_INT64(position));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_open_uri(struct dbus *dbus, char *player, char *uri, struct dbus_msg *reply) {
    struct dbus_msg msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = DBUS_MSG_FLAG_NO_REPLY_EXPECTED;
    msg.version = DBUS_PROTOCOL_VERSION;
    dbus_serial_next(dbus, &msg.serial);

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH(MPRIS_PATH);
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING(MPRIS_INTERFACE_PLAYER);
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING(player);
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("OpenUri");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);
    msg.fields[DBUS_FIELD_CODE_SIGNATURE] = DBUS_VALUE_SIGNATURE("s");

    da_push(msg.body, DBUS_VALUE_STRING(uri));

    if (dbus_send(dbus, msg, reply) != DBUS_STATUS_OK) return -1;
    return 0;
}

MPRISDEF int mpris_player_all(struct dbus *dbus, struct dbus_string_array *list) {
    struct dbus_msg names = {0};

    do {
        if (dbus_call_list_names(dbus, &names) != DBUS_STATUS_OK) break;
        if (mpris_consume_string_array_with_prefix(MPRIS_PREFIX, list, &names.buf) != 0) break;

        dbus_message_free(&names);
        return 0;
    } while (0);

    dbus_message_free(&names);
    return -1;
}

MPRISDEF int mpris_player_playing(struct dbus *dbus, char *player) {
    struct dbus_msg property = {0};
    struct dbus_value status = DBUS_INIT_STRING;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "PlaybackStatus", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&status, &property.buf) != DBUS_STATUS_OK) break;
        if (strcmp("Playing", status.string) != 0) break;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_metadata_parse_field(struct dbus_buffer *buf, mpris_metadata_bitset_t fields, struct mpris_metadata *data) {
    struct dbus_value key = DBUS_INIT_STRING;
    struct dbus_value value = {0};

    if (dbus_value_unmarshal_skip(DBUS_TYPE_STRUCT, buf) != DBUS_STATUS_OK) return -1;
    if (dbus_value_unmarshal(&key, buf) != DBUS_STATUS_OK) return -1;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, buf) != DBUS_STATUS_OK) return -1;

    if (strcmp(key.string, "mpris:trackid") == 0) {
        if (fields & MPRIS_METADATA_TRACK_ID) {
            value.type = DBUS_TYPE_OBJECT_PATH;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->track_id = strdup(value.string);
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "mpris:length") == 0) {
        if (fields & MPRIS_METADATA_LENGTH) {
            value.type = DBUS_TYPE_UINT64;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->length = value.uint64;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT64, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "mpris:artUrl") == 0) {
        if (fields & MPRIS_METADATA_ART_URL) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->art_url = strdup(value.string);
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:album") == 0) {
        if (fields & MPRIS_METADATA_ALBUM) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->album = strdup(value.string);
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:audioBPM") == 0) {
        if (fields & MPRIS_METADATA_AUDIO_BPM) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->audio_bpm = value.uint32;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:title") == 0) {
        if (fields & MPRIS_METADATA_TITLE) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->title = strdup(value.string);
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:url") == 0) {
        if (fields & MPRIS_METADATA_URL) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->url = strdup(value.string);
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:trackNumber") == 0) {
        if (fields & MPRIS_METADATA_TRACK_NUMBER) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->track_number = value.uint32;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:useCount") == 0) {
        if (fields & MPRIS_METADATA_USE_COUNT) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->use_count = value.uint32;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:userRating") == 0) {
        if (fields & MPRIS_METADATA_USER_RATING) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, buf) != DBUS_STATUS_OK) return -1;
            data->user_rating = value.uint32;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:artist") == 0) {
        if (fields & MPRIS_METADATA_ARTIST) {
            if (mpris_consume_string_array(&data->artist, buf) != DBUS_STATUS_OK) return -1;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:albumArtist") == 0) {
        if (fields & MPRIS_METADATA_ALBUM_ARTISTS) {
            if (mpris_consume_string_array(&data->album_artists, buf) != DBUS_STATUS_OK) return -1;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, buf) != DBUS_STATUS_OK) return -1;

    } else if (strcmp(key.string, "xesam:genre") == 0) {
        if (fields & MPRIS_METADATA_GENRES) {
            if (mpris_consume_string_array(&data->genres, buf) != DBUS_STATUS_OK) return -1;
            return 0;
        }

        if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, buf) != DBUS_STATUS_OK) return -1;

    }

    return 0;
}

MPRISDEF int mpris_metadata_parse_fields(struct dbus_buffer *buf, mpris_metadata_bitset_t fields, struct mpris_metadata *data) {
    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, buf) != DBUS_STATUS_OK) return -1;

    uint32_t end = buf->count + array.uint32;
    while (buf->count < end) {
        if (mpris_metadata_parse_field(buf, fields, data) != 0) return -1;
    }

    return 0;
}

MPRISDEF int mpris_player_metadata(struct dbus *dbus, char *player, mpris_metadata_bitset_t fields, struct mpris_metadata *data) {
    struct dbus_msg metadata = {0};
    
    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Metadata", &metadata) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.buf) != DBUS_STATUS_OK) break;
        if (mpris_metadata_parse_fields(&metadata.buf, fields, data) != 0) break;

        dbus_message_free(&metadata);
        return 0;
    } while (0);

    dbus_message_free(&metadata);
    return -1;
}

MPRISDEF int mpris_playback_status_from_string(char *string, enum mpris_playback_status *status) {
    if (strcmp("Playing", string) == 0) *status = MPRIS_PLAYBACK_STATUS_PLAYING;
    else if (strcmp("Paused", string) == 0) *status = MPRIS_PLAYBACK_STATUS_PAUSED;
    else if (strcmp("Stopped", string) == 0) *status = MPRIS_PLAYBACK_STATUS_STOPPED;
    else *status = MPRIS_PLAYBACK_STATUS_UNKNOWN;
    return 0;
}

MPRISDEF int mpris_loop_status_from_string(char *string, enum mpris_loop_status *status) {
    if (strcmp("None", string) == 0) *status = MPRIS_LOOP_STATUS_NONE;
    else if (strcmp("Track", string) == 0) *status = MPRIS_LOOP_STATUS_TRACK;
    else if (strcmp("Playlist", string) == 0) *status = MPRIS_LOOP_STATUS_PLAYLIST;
    else *status = MPRIS_LOOP_STATUS_UNKNOWN;
    return 0;
}

MPRISDEF int mpris_player_playback_status(struct dbus *dbus, char *player, enum mpris_playback_status *status) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_STRING;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "PlaybackStatus", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;

        mpris_playback_status_from_string(value.string, status);
        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status *status) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_STRING;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "LoopStatus", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;

        mpris_loop_status_from_string(value.string, status);
        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_position(struct dbus *dbus, char *player, uint64_t *position) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_INT64;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Position", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *position = value.int64;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_volume(struct dbus *dbus, char *player, double *volume) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_DOUBLE;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Volume", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *volume = value._double;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_rate(struct dbus *dbus, char *player, double *rate) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_DOUBLE;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Rate", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *rate = value._double;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_shuffle(struct dbus *dbus, char *player, bool *shuffle) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_BOOLEAN;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Shuffle", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *shuffle = (bool) value.uint32;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_minimum_rate(struct dbus *dbus, char *player, double *min) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_DOUBLE;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "MinimumRate", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *min = value._double;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_maximum_rate(struct dbus *dbus, char *player, double *max) {
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_DOUBLE;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "MaximumRate", &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *max = value._double;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_can(struct dbus *dbus, char *player, enum mpris_permission permission, bool *can) {
    char *prop = mpris_permission_label[permission];
    struct dbus_msg property = {0};
    struct dbus_value value = DBUS_INIT_BOOLEAN;

    do {
        if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, prop, &property) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != DBUS_STATUS_OK) break;
        if (dbus_value_unmarshal(&value, &property.buf) != DBUS_STATUS_OK) break;
        *can = (bool) value.uint32;

        dbus_message_free(&property);
        return 0;
    } while (0);

    dbus_message_free(&property);
    return -1;
}

MPRISDEF int mpris_player_set_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status status) {
    if (status == MPRIS_LOOP_STATUS_UNKNOWN) return -1;

    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("s"),
        DBUS_VALUE_STRING(mpris_loop_status_label[status])
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};

    do {
        if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "LoopStatus", body, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
            if (error.type != DBUS_TYPE_INVALID) printf("error: mpris_player_set_loop_status: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);
        return 0;
    } while (0);

    dbus_message_free(&reply);
    return -1;
}

MPRISDEF int mpris_player_set_volume(struct dbus *dbus, char *player, double volume) {
    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("d"),
        DBUS_VALUE_DOUBLE(volume)
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};

    do {
        if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Volume", body, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
            if (error.type != DBUS_TYPE_INVALID) printf("error: mpris_player_set_volume: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);
        return 0;
    } while (0);

    dbus_message_free(&reply);
    return -1;
}

MPRISDEF int mpris_player_set_rate(struct dbus *dbus, char *player, double rate) {
    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("d"),
        DBUS_VALUE_DOUBLE(rate)
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};

    do {
        if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Rate", body, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
            if (error.type != DBUS_TYPE_INVALID) printf("error: mpris_player_set_rate: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);
        return 0;
    } while (0);

    dbus_message_free(&reply);
    return -1;
}

MPRISDEF int mpris_player_set_shuffle(struct dbus *dbus, char *player, bool shuffle) {
    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("d"),
        DBUS_VALUE_BOOLEAN(shuffle)
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};

    do {
        if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_INTERFACE_PLAYER, "Shuffle", body, &reply) != DBUS_STATUS_OK) break;
        if (reply.type == DBUS_MSG_TYPE_ERROR) {
            struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
            if (error.type != DBUS_TYPE_INVALID) printf("error: mpris_player_set_shuffle: %s\n", error.string);
            break;
        }

        dbus_message_free(&reply);
        return 0;
    } while (0);

    dbus_message_free(&reply);
    return -1;
}
#endif // MPRIS_IMPLEMENTATION
