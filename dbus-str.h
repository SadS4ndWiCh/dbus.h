#ifndef __DBUS_STRING_H
#define __DBUS_STRING_H

typedef struct {
    char *data;
    size_t length;
} DBUS_String;

typedef struct {
    DBUS_String *items;
    size_t count;
    size_t capacity;
} DBUS_String_List;

#endif
