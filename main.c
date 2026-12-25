#include <poll.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DBUS_IMPLEMENTATION
#include "dbus.h"

struct dbus_pending_context {
    struct dbus_t *dbus;
    struct dbus_pending_replies *pendings;
};

struct dbus_pending_reply {
    void (*handler)(struct dbus_pending_context context, struct dbus_msg_t reply, void *data);
    void *data;
    uint32_t serial;
};

struct dbus_pending_replies {
    struct dbus_pending_context context;
    struct dbus_pending_reply *items;
    uint32_t count;
    uint32_t capacity;
};

void handle_dbus_request_hello(struct dbus_pending_context context, struct dbus_msg_t reply, void *data) {
    (void) context;
    (void) data;

    struct dbus_value_t name = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&name, &reply.body) != 0) return;

    context.dbus->name = strdup(name.string);
    context.dbus->name_length = name.uint32;

    dbus_value_free(&name);
    dbus_message_free(&reply);
}

int dbus_pending_push(struct dbus_pending_replies *pendings, struct dbus_pending_reply pending) {
    if (pendings->items == NULL) {
        pendings->count = 0;
        pendings->capacity = 64;
        pendings->items = malloc(sizeof(struct dbus_pending_reply) * pendings->capacity);
        if (pendings->items == NULL) return -1;
    }

    if (pendings->count == pendings->capacity) {
        pendings->capacity *= 1.5f;
        pendings->items = realloc(pendings->items, sizeof(struct dbus_pending_reply) * pendings->capacity);
        if (pendings->items == NULL) return -1;
    }

    pendings->items[pendings->count] = pending;
    pendings->count += 1;

    return 0;
}

int dbus_pending_pop(struct dbus_pending_replies *pendings, uint32_t index) {
    if (index >= pendings->count) return -1;
    pendings->items[index] = pendings->items[pendings->count - 1];
    pendings->count -= 1;
    return 0;
}

int dbus_handle_messages(struct dbus_t *dbus, struct dbus_pending_replies *pendings) {
    struct pollfd pfds[] = {{
        .fd = dbus->fd,
        .events = POLLIN
    }};

    int ready = poll(pfds, 1, 250);
    if (ready == -1) return -1;
    if (ready == 0) return 0;
    if (pfds[0].revents & POLLERR) return -1;
    if (pfds[0].revents & POLLHUP) return -1;
    if ((pfds[0].revents & ~(POLLIN)) == pfds[0].revents) return 0;

    struct dbus_msg_t reply = {0};
    if (dbus_receive(dbus, &reply) != 0) return -1;

    if (pendings->count == 0) {
        dbus_message_free(&reply);
        return 0;
    }

    uint8_t found = 0;
    for (uint32_t i = 0; i < pendings->count; ++i) {
        struct dbus_pending_reply pending = pendings->items[i];
        if (reply.fields[DBUS_FIELD_CODE_REPLY_SERIAL].uint32 == pending.serial) {
            found = 1;
            pending.handler(pendings->context, reply, pending.data);
            dbus_pending_pop(pendings, i);
            break;
        }
    }
    if (found == 0) dbus_message_free(&reply);

    return 0;
}

int dbus_call_hello(struct dbus_t *dbus) {
    struct dbus_msg_t msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    if (dbus_serial_next(dbus, &msg.serial) != 0) return -1;

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("Hello");

    if (dbus_send(dbus, msg) != 0) return -1;

    struct dbus_msg_t reply = {0};
    if (dbus_receive(dbus, &reply) != 0) return -1;

    struct dbus_value_t name = DBUS_INIT_STRING;
    if (dbus_value_unmarshal(&name, &reply.body) != 0) return -1;

    dbus->name = strdup(name.string);
    dbus->name_length = name.uint32;

    dbus_value_free(&name);
    dbus_message_free(&reply);

    return 0;
}

void handle_list_names(struct dbus_pending_context context, struct dbus_msg_t reply, void *data) {
    (void) context;
    (void) data;

    struct dbus_value_t array = DBUS_INIT_ARRAY;
    if (dbus_value_unmarshal(&array, &reply.body) != 0) return;

    while (reply.body.count < reply.body.capacity) {
        struct dbus_value_t name = DBUS_INIT_STRING;
        if (dbus_value_unmarshal(&name, &reply.body) != 0) return;
        printf("Name found: %s\n", name.string);

        dbus_value_free(&name);
    }
}

int dbus_call_list_names(struct dbus_t *dbus, struct dbus_pending_replies *pendings) {
    struct dbus_msg_t msg = {0};
    msg.endian = DBUS_ENDIAN_LITTLE;
    msg.type = DBUS_MSG_TYPE_METHOD_CALL;
    msg.flags = 0;
    msg.version = DBUS_PROTOCOL_VERSION;
    if (dbus_serial_next(dbus, &msg.serial) != 0) return -1;

    msg.fields[DBUS_FIELD_CODE_PATH] = DBUS_VALUE_PATH("/org/freedesktop/DBus");
    msg.fields[DBUS_FIELD_CODE_INTERFACE] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_DESTINATION] = DBUS_VALUE_STRING("org.freedesktop.DBus");
    msg.fields[DBUS_FIELD_CODE_MEMBER] = DBUS_VALUE_STRING("ListNames");
    msg.fields[DBUS_FIELD_CODE_SENDER] = DBUS_VALUE_STRING(dbus->name);

    if (dbus_send(dbus, msg) != 0) return -1;

    dbus_pending_push(pendings, (struct dbus_pending_reply) {
        .serial = msg.serial,
        .handler = handle_list_names
    });

    return 0;
}

int main(void) {
    struct dbus_t dbus = {0};

    if (dbus_init(&dbus, "/run/user/1000/bus") != 0) return 1;
    if (dbus_call_hello(&dbus) != 0) return 1;

    struct dbus_pending_replies pendings = {0};
    pendings.context.dbus = &dbus;
    pendings.context.pendings = &pendings;

    dbus_call_list_names(&dbus, &pendings);

    while (1) {
        dbus_handle_messages(&dbus, &pendings);
    }

    close(dbus.fd);
    return 0;
}
