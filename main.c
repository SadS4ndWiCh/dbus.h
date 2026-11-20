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

    DBUS_String status = mpris_property_status(&dbus, "org.mpris.MediaPlayer2.cmus");
    if (status.length == 0) return 1;

    printf("Status: %s\n", status.data);

    DBUS_close(&dbus);
    return 0;
}
