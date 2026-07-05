#include "app.h"
#include "appwin.h"
#include "database.h"

/* ── Instance structure ─────────────────────────────────────── */

struct _EvChargingApp {
    GtkApplication parent;
};

G_DEFINE_TYPE (EvChargingApp, ev_charging_app, GTK_TYPE_APPLICATION)

/* ── Constructor ────────────────────────────────────────────── */

EvChargingApp *
ev_charging_app_new (void)
{
    return g_object_new (EV_CHARGING_TYPE_APP,
                         "application-id", "org.evcharging.app",
                         "flags", G_APPLICATION_DEFAULT_FLAGS,
                         NULL);
}

/* ── Activate callback ──────────────────────────────────────── */

static void
ev_charging_app_activate (GApplication *app)
{
    /* Initialize database */
    db_init ();

    /* Create and show main window */
    EvChargingAppWindow *win = ev_charging_app_window_new (
        EV_CHARGING_APP (app));
    gtk_window_present (GTK_WINDOW (win));
}

/* ── GObject init ───────────────────────────────────────────── */

static void
ev_charging_app_init (EvChargingApp *app)
{
    /* Nothing to initialize */
}

/* ── GObject class init ─────────────────────────────────────── */

static void
ev_charging_app_class_init (EvChargingAppClass *class)
{
    GApplicationClass *app_class = G_APPLICATION_CLASS (class);
    app_class->activate = ev_charging_app_activate;
}