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

char *mpris_permission_label[] = {
    [MPRIS_PERMISSION_NEXT]    = "CanGoNext",
    [MPRIS_PERMISSION_PREV]    = "CanGoPrev",
    [MPRIS_PERMISSION_PLAY]    = "CanPlay",
    [MPRIS_PERMISSION_PAUSE]   = "CanPause",
    [MPRIS_PERMISSION_SEEK]    = "CanSeek",
    [MPRIS_PERMISSION_CONTROL] = "CanSeek",
};
static_assert(MPRIS_PERMISSION_TOTAL == 6, "Total of MPRIS permissions change from 6");

char *mpris_loop_status_label[] = {
    [MPRIS_LOOP_STATUS_NONE]     = "None",
    [MPRIS_LOOP_STATUS_TRACK]    = "Track",
    [MPRIS_LOOP_STATUS_PLAYLIST] = "Playlist",
};

char *MPRIS_PREFIX = "org.mpris.MediaPlayer2";
char *MPRIS_PATH = "/org/mpris/MediaPlayer2";
char *MPRIS_DEFAULT_INTERFACE = "org.mpris.MediaPlayer2";
char *MPRIS_PLAYER_INTERFACE = "org.mpris.MediaPlayer2.Player";
char *MPRIS_TRACKLIST_INTERFACE = "org.mpris.MediaPlayer2.TrackList";
char *MPRIS_PLAYLISTS_INTERFACE = "org.mpris.MediaPlayer2.Playlists";

int mpris_playback_status_from_string(char *string, enum mpris_playback_status *status);
int mpris_loop_status_from_string(char *string, enum mpris_loop_status *status);

int mpris_player_all(struct dbus *dbus, struct dbus_string_array *list);
int mpris_player_playing(struct dbus *dbus, char *player);
int mpris_player_metadata(struct dbus *dbus, char *player, mpris_metadata_bitset_t fields, struct mpris_metadata *data);
int mpris_player_playback_status(struct dbus *dbus, char *player, enum mpris_playback_status *status);
int mpris_player_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status *status);
int mpris_player_position(struct dbus *dbus, char *player, uint64_t *position);
int mpris_player_volume(struct dbus *dbus, char *player, double *volume);

int mpris_player_set_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status status);
int mpris_player_set_volume(struct dbus *dbus, char *player, double volume);

int mpris_player_can(struct dbus *dbus, char *player, enum mpris_permission permission, bool *can);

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
    if (dbus_value_unmarshal(&array, &names.buf) != 0) goto fail;

    while (names.buf.count < names.buf.capacity) {
        struct dbus_value name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&name, &names.buf) != 0) goto fail;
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
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value status = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&status, &property.buf) != 0) goto fail;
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
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.buf) != 0) goto fail;

    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, &metadata.buf) != 0) goto fail;

    struct dbus_value key = DBUS_INIT_STRING;
    struct dbus_value value = {0};

    while (metadata.buf.count < metadata.buf.capacity) {
        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRUCT, &metadata.buf) != 0) goto fail;
        if (dbus_value_unmarshal(&key, &metadata.buf) != 0) goto fail;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.buf) != 0) goto fail;

        if (strcmp(key.string, "mpris:trackid") == 0) {
            if (fields & MPRIS_METADATA_TRACK_ID) {
                value.type = DBUS_TYPE_OBJECT_PATH;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->track_id = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "mpris:length") == 0) {
            if (fields & MPRIS_METADATA_LENGTH) {
                value.type = DBUS_TYPE_UINT64;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->length = value.uint64;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT64, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "mpris:artUrl") == 0) {
            if (fields & MPRIS_METADATA_ART_URL) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->art_url = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:album") == 0) {
            if (fields & MPRIS_METADATA_ALBUM) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->album = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:audioBPM") == 0) {
            if (fields & MPRIS_METADATA_AUDIO_BPM) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->audio_bpm = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:title") == 0) {
            if (fields & MPRIS_METADATA_TITLE) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->title = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:url") == 0) {
            if (fields & MPRIS_METADATA_URL) {
                value.type = DBUS_TYPE_STRING;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->url = strdup(value.string);
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_STRING, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:trackNumber") == 0) {
            if (fields & MPRIS_METADATA_TRACK_NUMBER) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->track_number = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:useCount") == 0) {
            if (fields & MPRIS_METADATA_USE_COUNT) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->use_count = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:userRating") == 0) {
            if (fields & MPRIS_METADATA_USER_RATING) {
                value.type = DBUS_TYPE_UINT32;
                if (dbus_value_unmarshal(&value, &metadata.buf) != 0) goto fail;
                data->user_rating = value.uint32;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_UINT32, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:artist") == 0) {
            if (fields & MPRIS_METADATA_ARTIST) {
                if (mpris_consume_string_array(&data->artist, &metadata.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:albumArtist") == 0) {
            if (fields & MPRIS_METADATA_ALBUM_ARTISTS) {
                if (mpris_consume_string_array(&data->album_artists, &metadata.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:genre") == 0) {
            if (fields & MPRIS_METADATA_GENRES) {
                if (mpris_consume_string_array(&data->genres, &metadata.buf) != 0) goto fail;
                continue;
            }

            if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.buf) != 0) goto fail;

        }
    }

    dbus_message_free(&metadata);
    return 0;

fail:
    dbus_message_free(&metadata);
    return -1;
}

int mpris_playback_status_from_string(char *string, enum mpris_playback_status *status) {
    if (strcmp("Playing", string) == 0) *status = MPRIS_PLAYBACK_STATUS_PLAYING;
    else if (strcmp("Paused", string) == 0) *status = MPRIS_PLAYBACK_STATUS_PAUSED;
    else if (strcmp("Stopped", string) == 0) *status = MPRIS_PLAYBACK_STATUS_STOPPED;
    else *status = MPRIS_PLAYBACK_STATUS_UNKNOWN;
    return 0;
}

int mpris_loop_status_from_string(char *string, enum mpris_loop_status *status) {
    if (strcmp("None", string) == 0) *status = MPRIS_LOOP_STATUS_NONE;
    else if (strcmp("Track", string) == 0) *status = MPRIS_LOOP_STATUS_TRACK;
    else if (strcmp("Playlist", string) == 0) *status = MPRIS_LOOP_STATUS_PLAYLIST;
    else *status = MPRIS_LOOP_STATUS_UNKNOWN;
    return 0;
}

int mpris_player_playback_status(struct dbus *dbus, char *player, enum mpris_playback_status *status) {
    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "PlaybackStatus", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value value = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&value, &property.buf) != 0) goto fail;

    mpris_playback_status_from_string(value.string, status);
    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status *status) {
    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "LoopStatus", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value value = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&value, &property.buf) != 0) goto fail;

    mpris_loop_status_from_string(value.string, status);
    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_position(struct dbus *dbus, char *player, uint64_t *position) {
    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "Position", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value value = DBUS_INIT_INT64;
    if (dbus_value_unmarshal(&value, &property.buf) != 0) goto fail;
    *position = value.int64;

    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_volume(struct dbus *dbus, char *player, double *volume) {
    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "Volume", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value value = DBUS_INIT_DOUBLE;
    if (dbus_value_unmarshal(&value, &property.buf) != 0) goto fail;
    *volume = value._double;

    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_can(struct dbus *dbus, char *player, enum mpris_permission permission, bool *can) {
    char *prop = mpris_permission_label[permission];

    struct dbus_msg property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, prop, &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.buf) != 0) goto fail;

    struct dbus_value value = DBUS_INIT_BOOLEAN;
    if (dbus_value_unmarshal(&value, &property.buf) != 0) goto fail;
    *can = (bool) value.uint32;

    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

int mpris_player_set_loop_status(struct dbus *dbus, char *player, enum mpris_loop_status status) {
    if (status == MPRIS_LOOP_STATUS_UNKNOWN) return -1;

    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("s"),
        DBUS_VALUE_STRING(mpris_loop_status_label[status])
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};
    if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "LoopStatus", body, &reply) != 0) goto fail;
    if (reply.type == DBUS_MSG_TYPE_ERROR) {
        struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
        if (error.type == DBUS_TYPE_INVALID) goto fail;
        printf("error: mpris_player_set_loop_status: %s\n", error.string);
        goto fail;
    }

    dbus_message_free(&reply);
    return 0;
fail:
    dbus_message_free(&reply);
    return -1;
}

int mpris_player_set_volume(struct dbus *dbus, char *player, double volume) {
    struct dbus_value values[] = {
        DBUS_VALUE_VARIANT("d"),
        DBUS_VALUE_DOUBLE(volume)
    };

    struct dbus_value_list body = {0};
    body.items = values;
    body.count = 2;

    struct dbus_msg reply = {0};
    if (dbus_call_set_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "Volume", body, &reply) != 0) goto fail;
    if (reply.type == DBUS_MSG_TYPE_ERROR) {
        struct dbus_value error = reply.fields[DBUS_FIELD_CODE_ERROR_NAME];
        if (error.type == DBUS_TYPE_INVALID) goto fail;
        printf("error: mpris_player_set_loop_status: %s\n", error.string);
        goto fail;
    }

    dbus_message_free(&reply);
    return 0;
fail:
    dbus_message_free(&reply);
    return -1;
}
#endif // MPRIS_IMPLEMENTATION

#endif // __MPRIS_H
