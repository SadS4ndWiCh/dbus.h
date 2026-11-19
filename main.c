#include <stdio.h>

#define DBUS_IMPLEMENTATION
#include "dbus.h"

#define MPRIS_IMPLEMENTATION 
#include "mpris.h"

int main(void) {
    DBUS dbus = {0};

    if (!DBUS_init(&dbus)) return 1;
    if (!DBUS_auth(&dbus)) return 1;
    if (!DBUS_hello(&dbus)) return 1;

    mpris_call_action(&dbus, MPRIS_ACTION_TOGGLE);

    DBUS_close(&dbus);
    return 0;
}
