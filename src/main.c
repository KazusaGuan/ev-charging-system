#include "app.h"

int
main (int argc, char *argv[])
{
    return g_application_run (G_APPLICATION (ev_charging_app_new ()), argc, argv);
}