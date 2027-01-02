#include <stdio.h>
#include <signal.h>

#define DBUS_STATIC
#define DBUS_IMPLEMENTATION
#include "dbus.h"
#undef DBUS_IMPLEMENTATION

#define MPRIS_IMPLEMENTATION
#include "mpris.h"

#include "logger/file.h"

static volatile sig_atomic_t g_running = true;

void signal_handler(int sig) {
    switch (sig) {
        case SIGINT: g_running = false; break;
        default: exit(sig);
    }
}

struct player_info {
    char *track_id;
    char *name;
    char *music_title;
    uint64_t length;
    uint64_t position;
    uint64_t start_at;
    double volume;
    enum mpris_playback_status status;
};

struct players_info {
    struct player_info *items;
    uint32_t count;
    uint32_t capacity;
};

const char *playback_status_label[] = {
    [MPRIS_PLAYBACK_STATUS_PLAYING] = "playing",
    [MPRIS_PLAYBACK_STATUS_PAUSED] = "paused",
    [MPRIS_PLAYBACK_STATUS_STOPPED] = "stopped",
    [MPRIS_PLAYBACK_STATUS_UNKNOWN] = "unknown",
};

static int dbus_setup(struct dbus *dbus, pthread_t *worker) {
    if (dbus_init(dbus, "/run/user/1000/bus") != DBUS_STATUS_OK) return -1;
    if (pthread_create(worker, NULL, dbus_worker, dbus) != 0) return -1;
    if (dbus_call_hello(dbus) != DBUS_STATUS_OK) return -1;
    return 0;
}

static int dbus_free(struct dbus *dbus, pthread_t *worker) {
    for (uint32_t i = 0; i < dbus->signals.count; ++i) {
        struct dbus_signal signal = dbus->signals.items[i];
        if (dbus_call_signal_remove(dbus, signal) != DBUS_STATUS_OK) {
            fprintf(stderr, "error: dbus_signal_remove: failed to remove signal '%s'\n", signal.member);
        }
    }

    if (pthread_cancel(*worker) != 0) return -1;
    if (pthread_join(*worker, NULL) != 0) return -1;
    close(dbus->fd);
    return 0;
}

void client_method_example(struct dbus_method_data *data) {
    uint32_t serial = data->msg.serial;
    char *sender = data->msg.fields[DBUS_FIELD_CODE_SENDER].string;
    char *error_name = "org.freedesktop.DBus.Error.UnknownMethod";
    char *error_description = "Just got it wrong";

    dbus_client_reply_error(data->dbus, serial, sender, error_name, error_description);
}

static int client_setup_methods(struct dbus *dbus) {
    struct dbus_method method_example = {
        .interface = "org.music.Sample",
        .member = "Example",
        .handler = client_method_example,
        .data = NULL
    };

    if (dbus_client_method_add(dbus, method_example) != DBUS_STATUS_OK) return -1;
    return 0;
}

static int get_all_players(struct dbus *dbus, struct players_info *players) {
    struct dbus_string_array names = {0};

    do {
        if (mpris_player_all(dbus, &names) != 0) break;

        for (uint32_t i = 0; i < names.count; ++i) {
            struct player_info info = {0};
            info.name = names.items[i];
            da_push(*players, info);
        }

        return 0;
    } while (0);

    for (uint32_t i = 0; i < names.count; ++i) free(names.items[i]);
    return -1;
}

static int fetch_player_metadata(struct dbus *dbus, struct player_info *info) {
    mpris_metadata_bitset_t fields = 0;
    fields |= MPRIS_METADATA_TITLE;
    fields |= MPRIS_METADATA_LENGTH;
    fields |= MPRIS_METADATA_TRACK_ID;

    struct mpris_metadata metadata = {0};
    if (mpris_player_metadata(dbus, info->name, fields, &metadata) != 0) return -1;
    
    if (info->music_title != NULL) free(info->music_title);
    if (info->track_id != NULL) free(info->track_id);
    info->music_title = metadata.title;
    info->length = metadata.length;
    info->track_id = metadata.track_id;

    return 0;
}

static int initial_fetch(struct dbus *dbus, struct player_info *info) {
    if (fetch_player_metadata(dbus, info) != 0) return -1;
    if (mpris_player_playback_status(dbus, info->name, &info->status) != 0) return -1;
    if (mpris_player_volume(dbus, info->name, &info->volume) != 0) return -1;
    if (mpris_player_position(dbus, info->name, &info->position) != 0) return -1;
    return 0;
}

static int initial_fetch_players(struct dbus *dbus, struct players_info *players) {
    for (uint32_t i = 0; i < players->count; ++i) {
        if (initial_fetch(dbus, players->items + i) != 0) return -1;
    }

    return 0;
}

static int fetch_player_update(struct dbus *dbus, struct player_info *info) {
    if (info->status == MPRIS_PLAYBACK_STATUS_PLAYING) {
        if (mpris_player_position(dbus, info->name, &info->position) != 0) return -1;
    }
    return 0;
}

static void handle_change_player_interface(struct dbus *dbus, struct player_info *info, struct dbus_msg *msg) {
    (void) dbus;

    struct dbus_value array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, &msg->buf) != DBUS_STATUS_OK) return;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_DICT_ENTRY, &msg->buf) != DBUS_STATUS_OK) return;

    struct dbus_value key = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&key, &msg->buf) != DBUS_STATUS_OK) return;
    if (dbus_value_unmarshal_skip(DBUS_TYPE_VARIANT, &msg->buf) != DBUS_STATUS_OK) return;

    if (strcmp(key.string, "Volume") == 0) {
        struct dbus_value value = DBUS_INIT_DOUBLE;
        if (dbus_value_unmarshal(&value, &msg->buf) != DBUS_STATUS_OK) return;
        info->volume = value._double;

    } else if (strcmp(key.string, "PlaybackStatus") == 0) {
        struct dbus_value value = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&value, &msg->buf) != DBUS_STATUS_OK) return;
        mpris_playback_status_from_string(value.string, &info->status);

    } else if (strcmp(key.string, "Position") == 0) {
        struct dbus_value value = DBUS_INIT_UINT64;
        if (dbus_value_unmarshal(&value, &msg->buf) != DBUS_STATUS_OK) return;
        info->position = value.uint64;

    } else if (strcmp(key.string, "Metadata") == 0) {
        mpris_metadata_bitset_t fields = 0;
        fields |= MPRIS_METADATA_TITLE;
        fields |= MPRIS_METADATA_LENGTH;

        struct mpris_metadata metadata = {0};
        if (mpris_metadata_parse_fields(&msg->buf, fields, &metadata) != 0) return;

        if (info->music_title != NULL) free(info->music_title);
        info->music_title = metadata.title;
        info->length = metadata.length;
    }
}

static void on_music_update(struct dbus_signal_data *data) {
    struct player_info *info = data->data;
    struct dbus_msg *signal = &data->msg;

    struct dbus_value interface = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&interface, &signal->buf) != DBUS_STATUS_OK) return;

    if (strcmp(MPRIS_INTERFACE_PLAYER, interface.string) == 0) {
        handle_change_player_interface(data->dbus, info, signal);
    }
}

static int create_players_signals(struct dbus *dbus, struct players_info *players) {
    for (uint32_t i = 0; i < players->count; ++i) {
        struct player_info *info = &players->items[i];

        struct dbus_msg owner = {0};
        if (dbus_call_get_name_owner(dbus, info->name, &owner) != DBUS_STATUS_OK) return -1;

        struct dbus_value unique_name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&unique_name, &owner.buf) != DBUS_STATUS_OK) return -1;

        struct dbus_signal signal = {
            .sender = strdup(unique_name.string),
            .interface = "org.freedesktop.DBus.Properties",
            .member = "PropertiesChanged",
            .handler = (void*) on_music_update,
            .data = info
        };

        dbus_message_free(&owner);
        if (dbus_call_signal_add(dbus, signal) != DBUS_STATUS_OK) return -1;
    }

    return 0;
}

static void update(struct dbus *dbus, struct players_info *players) {
    for (uint32_t i = 0; i < players->count; ++i) {
        fetch_player_update(dbus, players->items + i);
    }
}

static void render(struct players_info *players) {
    printf("\e[u");
    for (uint32_t i = 0; i < players->count; ++i) {
        struct player_info info = players->items[i];
        printf("\e[K(%s) [%s] <%02ld:%02ld - %02ld:%02ld> Vol %d%%: %s\r",
            info.name, playback_status_label[info.status],
            info.position / 1000 / 1000 / 60, info.position / 1000 / 1000 % 60,
            info.length / 1000 / 1000 / 60, info.length / 1000 / 1000 % 60,
            (int) info.volume * 100,
            info.music_title
        );
        printf("\e[1B");
    }
    fflush(stdout);
}

static void loop(struct dbus *dbus, struct players_info *players) {
    dbus_log(DBUS_LOG_INFO, "Loop started\n");
    while (g_running) {
        dbus_handle_ready_signals(dbus);
        dbus_handle_ready_methods(dbus);
        update(dbus, players);
        render(players);
        sleep(1);
    }
}

int main(void) {
    printf("\e[s");
    fflush(stdout);
    signal(SIGINT, signal_handler);

    struct dbus dbus = {0};
    pthread_t worker = {0};
    struct players_info players = {0};

    dbus_set_log_handler(logger_file_handler);

    do {
        if (dbus_setup(&dbus, &worker) != 0) break;
        if (get_all_players(&dbus, &players) != 0) break;
        if (create_players_signals(&dbus, &players) != 0) break;
        if (initial_fetch_players(&dbus, &players) != 0) break;
        if (client_setup_methods(&dbus) != 0) break;

        loop(&dbus, &players);
    } while (0);

    dbus_free(&dbus, &worker);
    return 0;
}
