#include <stdio.h>
#include <signal.h>

#define DBUS_IMPLEMENTATION
#include "dbus.h"

#define MPRIS_IMPLEMENTATION
#include "mpris.h"

static volatile sig_atomic_t g_running = true;

void signal_handler(int sig) {
    switch (sig) {
        case SIGINT: g_running = false; break;
        default: exit(sig);
    }
}

struct player_info {
    char *name;
    char *music_title;
};

struct players_info {
    struct player_info *items;
    uint32_t count;
    uint32_t capacity;
};

void *worker_fn(void *dbus) {
    dbus_worker(dbus);
    return NULL;
}

static int dbus_setup(struct dbus_t *dbus, pthread_t *worker) {
    if (dbus_init(dbus, "/run/user/1000/bus") != 0) return -1;
    if (pthread_create(worker, NULL, worker_fn, dbus) != 0) return -1;
    if (dbus_call_hello(dbus) != 0) return -1;
    return 0;
}

static int dbus_free(struct dbus_t *dbus, pthread_t *worker) {
    for (uint32_t i = 0; i < dbus->signals.count; ++i) {
        struct dbus_signal_t signal = dbus->signals.items[i];
        if (dbus_signal_remove(dbus, signal) != 0) {
            fprintf(stderr, "error: dbus_signal_remove: failed to remove signal '%s'\n", signal.member);
        }
    }

    if (pthread_cancel(*worker) != 0) return -1;
    if (pthread_join(*worker, NULL) != 0) return -1;
    close(dbus->fd);
    return 0;
}

static int get_all_players(struct dbus_t *dbus, struct players_info *players) {
    struct dbus_string_array_t names = {0};
    if (mpris_player_all(dbus, &names) != 0) goto fail;

    for (uint32_t i = 0; i < names.count; ++i) {
        struct player_info info = { .name = names.items[i] };
        da_push(*players, info);
    }
    return 0;

fail:
    for (uint32_t i = 0; i < names.count; ++i) free(names.items[i]);
    return -1;
}

static int fetch_player_metadata(struct dbus_t *dbus, struct player_info *info) {
    struct mpris_metadata metadata = {0};
    if (mpris_player_metadata(dbus, info->name, &metadata) != 0) goto out;
    
    if (info->music_title != NULL) free(info->music_title);
    info->music_title = metadata.title;

out:
    if (metadata.track_id != NULL) free(metadata.track_id);
    if (metadata.url != NULL) free(metadata.url);
    if (metadata.album != NULL) free(metadata.album);
    if (metadata.art_url != NULL) free(metadata.art_url);

    for (uint32_t i = 0; i < metadata.artist.count; ++i) free(metadata.artist.items[i]);
    for (uint32_t i = 0; i < metadata.album_artists.count; ++i) free(metadata.album_artists.items[i]);
    for (uint32_t i = 0; i < metadata.genres.count; ++i) free(metadata.genres.items[i]);

    if (metadata.artist.items != NULL) free(metadata.artist.items);
    if (metadata.album_artists.items != NULL) free(metadata.album_artists.items);
    if (metadata.genres.items != NULL) free(metadata.genres.items);

    return 0;
}

static void on_music_update(struct dbus_signal_data *data) {
    fetch_player_metadata(data->dbus, data->data);
}

static int create_players_signals(struct dbus_t *dbus, struct players_info *players) {
    for (uint32_t i = 0; i < players->count; ++i) {
        struct player_info *info = &players->items[i];

        struct dbus_msg_t owner = {0};
        if (dbus_call_get_name_owner(dbus, info->name, &owner) != 0) return -1;

        struct dbus_value_t unique_name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&unique_name, &owner.body.buf) != 0) return -1;

        struct dbus_signal_t signal = {
            .sender = strdup(unique_name.string),
            .interface = "org.freedesktop.DBus.Properties",
            .member = "PropertiesChanged",
            .handler = (void*) on_music_update,
            .data = info
        };

        dbus_message_free(&owner);
        if (dbus_signal_add(dbus, signal) != 0) return -1;
    }

    return 0;
}

int main(void) {
    signal(SIGINT, signal_handler);

    struct dbus_t dbus = {0};
    pthread_t worker = {0};
    if (dbus_setup(&dbus, &worker) != 0) goto fail;

    struct players_info players = {0};
    if (get_all_players(&dbus, &players) != 0) goto fail;
    if (create_players_signals(&dbus, &players) != 0) goto fail;

    for (uint32_t i = 0; i < players.count; ++i) {
        fetch_player_metadata(&dbus, players.items + i);
    }

    printf("\e[s");
    fflush(stdout);
    while (g_running) {
        dbus_handle_ready_signals(&dbus);

        printf("\e[u");
        for (uint32_t i = 0; i < players.count; ++i) {
            struct player_info info = players.items[i];
            printf("\e[K(%s): %s\r\e[1B", info.name, info.music_title);
        }

        fflush(stdout);
        sleep(1);
    }

    dbus_free(&dbus, &worker);
    return 0;

fail:
    dbus_free(&dbus, &worker);
    return 1;
}
