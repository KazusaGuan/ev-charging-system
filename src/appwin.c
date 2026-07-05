#include "appwin.h"
#include "login.h"
#include "dashboard.h"
#include "vehicle.h"

#include <string.h>

/* ── Instance structure ─────────────────────────────────────── */

struct _EvChargingAppWindow {
    GtkApplicationWindow parent;
    GtkWidget *stack;           /* GtkStack page container */
    GtkWidget *header_bar;      /* Top header bar */
    GtkWidget *status_label;    /* Bottom status bar */
    User      *current_user;    /* Current logged-in user */
    Vehicle   *current_vehicle; /* Current selected vehicle */
};

G_DEFINE_TYPE (EvChargingAppWindow, ev_charging_app_window, GTK_TYPE_APPLICATION_WINDOW)

/* ── Forward declare callbacks ──────────────────────────────── */

static gboolean on_window_close_request (GtkWindow *window, gpointer user_data);
static void on_status_clear_timeout (gpointer user_data);

/* ── Constructor ────────────────────────────────────────────── */

EvChargingAppWindow *
ev_charging_app_window_new (EvChargingApp *app)
{
    return g_object_new (EV_CHARGING_TYPE_APP_WINDOW,
                         "application", app,
                         NULL);
}

/* ── GObject dispose ────────────────────────────────────────── */

static void
ev_charging_app_window_dispose (GObject *object)
{
    EvChargingAppWindow *win = EV_CHARGING_APP_WINDOW (object);

    g_clear_pointer (&win->current_user, g_free);
    g_clear_pointer (&win->current_vehicle, g_free);

    G_OBJECT_CLASS (ev_charging_app_window_parent_class)->dispose (object);
}

/* ── Public: stack ──────────────────────────────────────────── */

GtkWidget *
ev_charging_app_window_get_stack (EvChargingAppWindow *win)
{
    g_return_val_if_fail (EV_CHARGING_IS_APP_WINDOW (win), NULL);
    return win->stack;
}

/* ── Public: switch page ────────────────────────────────────── */

void
ev_charging_app_window_switch_page (EvChargingAppWindow *win, const char *name)
{
    g_return_if_fail (EV_CHARGING_IS_APP_WINDOW (win));

    gtk_stack_set_visible_child_name (GTK_STACK (win->stack), name);

    /* Trigger page-specific refresh */
    if (g_strcmp0 (name, "dashboard") == 0)
        dashboard_refresh (win);
    else if (g_strcmp0 (name, "vehicle") == 0)
        vehicle_page_refresh (win);

    /* Update header bar title */
    if (g_strcmp0 (name, "login") == 0)
        gtk_header_bar_set_title_widget (GTK_HEADER_BAR (win->header_bar),
                                         gtk_label_new (""));
    else if (g_strcmp0 (name, "dashboard") == 0)
        gtk_header_bar_set_title_widget (GTK_HEADER_BAR (win->header_bar),
                                         gtk_label_new ("仪表盘"));
    else if (g_strcmp0 (name, "vehicle") == 0)
        gtk_header_bar_set_title_widget (GTK_HEADER_BAR (win->header_bar),
                                         gtk_label_new ("车辆管理"));
}

/* ── Public: current user ───────────────────────────────────── */

User *
ev_charging_app_window_get_current_user (EvChargingAppWindow *win)
{
    g_return_val_if_fail (EV_CHARGING_IS_APP_WINDOW (win), NULL);
    return win->current_user;
}

void
ev_charging_app_window_set_current_user (EvChargingAppWindow *win, User *user)
{
    g_return_if_fail (EV_CHARGING_IS_APP_WINDOW (win));

    g_clear_pointer (&win->current_user, g_free);

    if (user != NULL)
        win->current_user = g_memdup2 (user, sizeof (User));
}

/* ── Public: current vehicle ────────────────────────────────── */

Vehicle *
ev_charging_app_window_get_current_vehicle (EvChargingAppWindow *win)
{
    g_return_val_if_fail (EV_CHARGING_IS_APP_WINDOW (win), NULL);
    return win->current_vehicle;
}

void
ev_charging_app_window_set_current_vehicle (EvChargingAppWindow *win,
                                             Vehicle *vehicle)
{
    g_return_if_fail (EV_CHARGING_IS_APP_WINDOW (win));

    g_clear_pointer (&win->current_vehicle, g_free);

    if (vehicle != NULL)
        win->current_vehicle = g_memdup2 (vehicle, sizeof (Vehicle));
}

/* ── Public: show message ───────────────────────────────────── */

void
ev_charging_app_window_show_message (EvChargingAppWindow *win, const char *msg)
{
    g_return_if_fail (EV_CHARGING_IS_APP_WINDOW (win));

    gtk_label_set_text (GTK_LABEL (win->status_label), msg);

    /* Auto-clear after 3 seconds */
    g_timeout_add_once (3000, on_status_clear_timeout, win->status_label);
}

/* ── Status clear timeout ───────────────────────────────────── */

static void
on_status_clear_timeout (gpointer user_data)
{
    gtk_label_set_text (GTK_LABEL (user_data), "");
}

/* ── Window close ───────────────────────────────────────────── */

static gboolean
on_window_close_request (GtkWindow *window, gpointer user_data)
{
    /* Allow closing - no unsaved state to check in Phase 1 */
    return FALSE;
}

/* ── Load CSS ───────────────────────────────────────────────── */

static void
load_css (void)
{
    GtkCssProvider *provider = gtk_css_provider_new ();

    /* Try to load CSS from css/style.css */
    g_autofree char *css_path = g_build_filename ("css", "style.css", NULL);
    gtk_css_provider_load_from_path (provider, css_path);

    gtk_style_context_add_provider_for_display (
        gdk_display_get_default (),
        GTK_STYLE_PROVIDER (provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    g_object_unref (provider);
}

/* ── GObject init ───────────────────────────────────────────── */

static void
ev_charging_app_window_init (EvChargingAppWindow *win)
{
    /* Window setup */
    gtk_window_set_title (GTK_WINDOW (win), "新能源汽车自动充电系统");
    gtk_window_set_default_size (GTK_WINDOW (win), 1024, 768);

    /* Header bar */
    win->header_bar = gtk_header_bar_new ();
    gtk_header_bar_set_show_title_buttons (GTK_HEADER_BAR (win->header_bar), TRUE);
    gtk_window_set_titlebar (GTK_WINDOW (win), win->header_bar);

    /* Main vertical box: stack + status bar */
    GtkWidget *main_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

    /* GtkStack for page switching */
    win->stack = gtk_stack_new ();
    gtk_stack_set_transition_type (GTK_STACK (win->stack),
                                    GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_stack_set_transition_duration (GTK_STACK (win->stack), 300);
    gtk_widget_set_vexpand (win->stack, TRUE);
    gtk_widget_set_hexpand (win->stack, TRUE);

    /* Register pages */
    gtk_stack_add_named (GTK_STACK (win->stack),
                         login_page_new (win), "login");
    gtk_stack_add_named (GTK_STACK (win->stack),
                         dashboard_page_new (win), "dashboard");
    gtk_stack_add_named (GTK_STACK (win->stack),
                         vehicle_page_new (win), "vehicle");

    /* Default to login page */
    gtk_stack_set_visible_child_name (GTK_STACK (win->stack), "login");

    gtk_box_append (GTK_BOX (main_box), win->stack);

    /* Status bar */
    GtkWidget *status_bar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class (status_bar, "status-bar");
    gtk_widget_set_margin_start (status_bar, 12);
    gtk_widget_set_margin_end (status_bar, 12);
    gtk_widget_set_margin_top (status_bar, 4);
    gtk_widget_set_margin_bottom (status_bar, 4);

    win->status_label = gtk_label_new ("");
    gtk_widget_add_css_class (win->status_label, "status-message");
    gtk_widget_set_halign (win->status_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (status_bar), win->status_label);

    gtk_box_append (GTK_BOX (main_box), status_bar);

    gtk_window_set_child (GTK_WINDOW (win), main_box);

    /* Connect close signal */
    g_signal_connect (win, "close-request",
                      G_CALLBACK (on_window_close_request), NULL);

    /* Load CSS */
    load_css ();
}

/* ── GObject class init ─────────────────────────────────────── */

static void
ev_charging_app_window_class_init (EvChargingAppWindowClass *class)
{
    GObjectClass *object_class = G_OBJECT_CLASS (class);
    object_class->dispose = ev_charging_app_window_dispose;
}