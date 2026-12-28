#ifndef __MPRIS_H
#define __MPRIS_H

#include "dbus.h"

struct mpris_metadata {
    char *track_id;
    char *title;
    char *url;
    char *album;
    char *art_url;
    struct dbus_string_array_t artist;
    struct dbus_string_array_t album_artists;
    struct dbus_string_array_t genres;
    uint64_t length;
    uint32_t track_number;
    uint32_t use_count;
    uint32_t user_rating;
    uint32_t audio_bpm;
};

char *MPRIS_PREFIX = "org.mpris.MediaPlayer2";
char *MPRIS_PATH = "/org/mpris/MediaPlayer2";
char *MPRIS_PLAYER_INTERFACE = "org.mpris.MediaPlayer2.Player";

int mpris_player_all(struct dbus_t *dbus, struct dbus_string_array_t *list);
int mpris_player_playing(struct dbus_t *dbus, char *player);
int mpris_player_metadata(struct dbus_t *dbus, char *player, struct mpris_metadata *data);

// Helpers

int mpris_consume_string_array(struct dbus_string_array_t *arr, struct dbus_buffer_t *buf);

#if defined(MPRIS_IMPLEMENTATION)
int mpris_consume_string_array(struct dbus_string_array_t *arr, struct dbus_buffer_t *buf) {
    struct dbus_value_t array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, buf) != 0) return -1;

    uint32_t end = buf->count + array.uint32;
    while (buf->count < end) {
        struct dbus_value_t string = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&string, buf) != 0) return -1;
        da_push(*arr, strdup(string.string));
    }

    return 0;
}

int mpris_player_all(struct dbus_t *dbus, struct dbus_string_array_t *list) {
    struct dbus_msg_t names = {0};
    if (dbus_call_list_names(dbus, &names) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &names.body.buf) != 0) goto fail;

    while (names.body.buf.count < names.body.buf.capacity) {
        struct dbus_value_t name = DBUS_INIT_STRING;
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

int mpris_player_playing(struct dbus_t *dbus, char *player) {
    struct dbus_msg_t property = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "PlaybackStatus", &property) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &property.body.buf) != 0) goto fail;

    struct dbus_value_t status = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&status, &property.body.buf) != 0) goto fail;
    if (strcmp("Playing", status.string) != 0) goto fail;

    dbus_message_free(&property);
    return 0;

fail:
    dbus_message_free(&property);
    return -1;
}

// TODO: accepts which fields wants to prevent unnecessary allocations
int mpris_player_metadata(struct dbus_t *dbus, char *player, struct mpris_metadata *data) {
    struct dbus_msg_t metadata = {0};
    if (dbus_call_get_property(dbus, MPRIS_PATH, player, MPRIS_PLAYER_INTERFACE, "Metadata", &metadata) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.body.buf) != 0) goto fail;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_ARRAY, &metadata.body.buf) != 0) goto fail;

    struct dbus_value_t key = DBUS_INIT_STRING;
    struct dbus_value_t value = {0};

    while (metadata.body.buf.count < metadata.body.buf.capacity) {
        if (dbus_value_unmarshal_skip(DBUS_TYPE_STRUCT, &metadata.body.buf) != 0) goto fail;
        if (dbus_value_unmarshal(&key, &metadata.body.buf) != 0) goto fail;
        if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &metadata.body.buf) != 0) goto fail;

        if (strcmp(key.string, "mpris:trackid") == 0) {
            value.type = DBUS_TYPE_OBJECT_PATH;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->track_id = strdup(value.string);

        } else if (strcmp(key.string, "mpris:length") == 0) {
            value.type = DBUS_TYPE_UINT64;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->length = value.uint64;

        } else if (strcmp(key.string, "mpris:artUrl") == 0) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->art_url = strdup(value.string);

        } else if (strcmp(key.string, "xesam:album") == 0) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->album = strdup(value.string);

        } else if (strcmp(key.string, "xesam:audioBPM") == 0) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->audio_bpm = value.uint32;

        } else if (strcmp(key.string, "xesam:title") == 0) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->title = strdup(value.string);

        } else if (strcmp(key.string, "xesam:url") == 0) {
            value.type = DBUS_TYPE_STRING;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->url = strdup(value.string);

        } else if (strcmp(key.string, "xesam:trackNumber") == 0) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->track_number = value.uint32;

        } else if (strcmp(key.string, "xesam:useCount") == 0) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->use_count = value.uint32;

        } else if (strcmp(key.string, "xesam:userRating") == 0) {
            value.type = DBUS_TYPE_UINT32;
            if (dbus_value_unmarshal(&value, &metadata.body.buf) != 0) goto fail;
            data->user_rating = value.uint32;

        } else if (strcmp(key.string, "xesam:artist") == 0) {
            if (mpris_consume_string_array(&data->artist, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:albumArtist") == 0) {
            if (mpris_consume_string_array(&data->album_artists, &metadata.body.buf) != 0) goto fail;

        } else if (strcmp(key.string, "xesam:genre") == 0) {
            if (mpris_consume_string_array(&data->genres, &metadata.body.buf) != 0) goto fail;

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
