#ifndef __MPRIS_H
#define __MPRIS_H

#include "dbus.h"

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
    MPRIS_METADATA_AUDIO_BPM     = 0x1 << 12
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

char *MPRIS_PREFIX = "org.mpris.MediaPlayer2";
char *MPRIS_PATH = "/org/mpris/MediaPlayer2";
char *MPRIS_PLAYER_INTERFACE = "org.mpris.MediaPlayer2.Player";

int mpris_player_all(struct dbus *dbus, struct dbus_string_array *list);
int mpris_player_playing(struct dbus *dbus, char *player);
int mpris_player_metadata(struct dbus *dbus, char *player, mpris_metadata_bitset_t fields, struct mpris_metadata *data);

// Helpers

int mpris_consume_string_array(struct dbus_string_array *arr, struct dbus_buffer *buf);

#if defined(MPRIS_IMPLEMENTATION)
int mpris_consume_string_array(struct dbus_string_array *arr, struct dbus_buffer *buf) {
    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, buf) != 0) return -1;

    uint32_t end = buf->count + array.uint32;
    while (buf->count < end) {
        struct dbus_value string = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&string, buf) != 0) return -1;
        da_push(*arr, strdup(string.string));
    }

    return 0;
}

int mpris_player_all(struct dbus *dbus, struct dbus_string_array *list) {
    struct dbus_msg names = {0};
    if (dbus_call_list_names(dbus, &names) != 0) goto fail;

    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, &names.body.buf) != 0) goto fail;

    while (names.body.buf.count < names.body.buf.capacity) {
        struct dbus_value name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&name, &names.body.buf) != 0) goto fail;
        if (strncmp(MPRIS_PREFIX, name.string, strlen(MPRIS_PREFIX)) != 0) continue;
        da_push(*list, strdup(name.string));
    }

    dbus_message_free(&names);
    return 0;

fail:
    dbus_message_free(&names);
    return -1;
}

int mpris_player_playing(struct dbus *dbus, char *player) {
    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "PlaybackStatus", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.body.buf) != 0) goto fail;

    struct dbus_value status = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&status, &property.body.buf) != 0) goto fail;
    if (strcmp("Playing", status.string) != 0) goto fail;

    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_metadata(struct dbus *dbus, char *player, mpris_metadata_bitset_t fields, struct mpris_metadata *data) {
    struct dbus_msg metadata = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "Metadata", &metadata) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.body.buf) != 0) goto fail;

    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, &metadata.body.buf) != 0) goto fail;

    struct dbus_value key = DBUS_INIT_STRING;
    struct dbus_value value = {0};

    while (metadata.body.buf.count < metadata.body.buf.capacity) {
        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRUCT, &metadata.body.buf) != 0) goto fail;
        if (dbus_value_unmarshal(&key, &metadata.body.buf) != 0) goto fail;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.body.buf) != 0) goto fail;

        if (strcmp(key.string, "mpris:trackid") == 0) {
            if (fields & MPRIS_METADATA_TRACK_ID) {
                value.type = DBUS_TYPE_OBJECT_PATH;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->track_id = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "mpris:length") == 0) {
            if (fields & MPRIS_METADATA_LENGTH) {
                value.type = DBUS_TYPE_UINT64;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->length = value.uint64;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT64, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "mpris:artUrl") == 0) {
            if (fields & MPRIS_METADATA_ART_URL) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->art_url = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:album") == 0) {
            if (fields & MPRIS_METADATA_ALBUM) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->album = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:audioBPM") == 0) {
            if (fields & MPRIS_METADATA_AUDIO_BPM) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->audio_bpm = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:title") == 0) {
            if (fields & MPRIS_METADATA_TITLE) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->title = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:url") == 0) {
            if (fields & MPRIS_METADATA_URL) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->url = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:trackNumber") == 0) {
            if (fields & MPRIS_METADATA_TRACK_NUMBER) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->track_number = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:useCount") == 0) {
            if (fields & MPRIS_METADATA_USE_COUNT) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->use_count = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:userRating") == 0) {
            if (fields & MPRIS_METADATA_USER_RATING) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
                data->user_rating = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:artist") == 0) {
            if (fields & MPRIS_METADATA_ARTIST) {
                if (mpris_consume_string_array(&data->artist, &metadata.body.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:albumArtist") == 0) {
            if (fields & MPRIS_METADATA_ALBUM_ARTISTS) {
                if (mpris_consume_string_array(&data->album_artists, &metadata.body.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:genre") == 0) {
            if (fields & MPRIS_METADATA_GENRES) {
                if (mpris_consume_string_array(&data->genres, &metadata.body.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.body.buf) != 0) goto fail;

        }
    }

    dbus_message_free(&metadata);
    return 0;

fail:
    dbus_message_free(&metadata);
    return -1;
}
#endif // MPRIS_IMPLEMENTATION

#endif // __MPRIS_H
