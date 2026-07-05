#include "dashboard.h"
#include "appwin.h"
#include "communication.h"
#include "models.h"

#include <string.h>

/* ── Internal data ──────────────────────────────────────────── */

typedef struct {
    EvChargingAppWindow *win;
    GtkWidget *vehicle_card;    /* Vehicle summary card */
    GtkWidget *plate_label;      /* Plate number */
    GtkWidget *battery_label;    /* Battery level */
    GtkWidget *range_label;      /* Estimated range */
    GtkWidget *welcome_label;    /* Welcome message */
} DashboardData;

/* ── Helper: calculate estimated range ──────────────────────── */

static double
calculate_range (Vehicle *v)
{
    if (v == NULL || v->efficiency <= 0.0)
        return 0.0;
    return (v->battery_level / v->efficiency) * 100.0;
}

/* ── Feature button callbacks ───────────────────────────────── */

static void
on_vehicle_btn_clicked (GtkButton *btn, gpointer user_data)
{
    DashboardData *data = (DashboardData *) user_data;
    ev_charging_app_window_switch_page (data->win, "vehicle");
}

static void
on_route_btn_clicked (GtkButton *btn, gpointer user_data)
{
    DashboardData *data = (DashboardData *) user_data;
    ev_charging_app_window_show_message (data->win, "路径规划功能将在 Phase 2 实现");
}

static void
on_charging_btn_clicked (GtkButton *btn, gpointer user_data)
{
    DashboardData *data = (DashboardData *) user_data;
    ev_charging_app_window_show_message (data->win, "充电模拟功能将在 Phase 2 实现");
}

static void
on_battery_btn_clicked (GtkButton *btn, gpointer user_data)
{
    DashboardData *data = (DashboardData *) user_data;
    ev_charging_app_window_show_message (data->win, "电池状态功能将在 Phase 2 实现");
}

static void
on_logout_clicked (GtkButton *btn, gpointer user_data)
{
    DashboardData *data = (DashboardData *) user_data;
    ev_charging_app_window_set_current_user (data->win, NULL);
    ev_charging_app_window_set_current_vehicle (data->win, NULL);
    ev_charging_app_window_switch_page (data->win, "login");
}

/* ── Build feature button ───────────────────────────────────── */

static GtkWidget *
build_feature_button (const char *label, const char *icon, const char *desc,
                      gboolean available, GCallback callback, gpointer user_data)
{
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start (box, 16);
    gtk_widget_set_margin_end (box, 16);
    gtk_widget_set_margin_top (box, 16);
    gtk_widget_set_margin_bottom (box, 16);
    gtk_widget_add_css_class (box, "feature-card");

    /* Icon */
    GtkWidget *icon_label = gtk_label_new (icon);
    gtk_widget_add_css_class (icon_label, "feature-icon");
    gtk_box_append (GTK_BOX (box), icon_label);

    /* Label */
    GtkWidget *name_label = gtk_label_new (label);
    gtk_widget_add_css_class (name_label, "feature-name");
    gtk_box_append (GTK_BOX (box), name_label);

    /* Description */
    GtkWidget *desc_label = gtk_label_new (desc);
    gtk_widget_add_css_class (desc_label, "feature-desc");
    gtk_box_append (GTK_BOX (box), desc_label);

    /* Button */
    GtkWidget *btn = gtk_button_new ();
    if (available)
    {
        gtk_button_set_label (GTK_BUTTON (btn), "进入");
        gtk_widget_add_css_class (btn, "feature-btn");
    }
    else
    {
        gtk_button_set_label (GTK_BUTTON (btn), "开发中");
        gtk_widget_set_sensitive (btn, FALSE);
        gtk_widget_add_css_class (btn, "feature-btn-disabled");
    }
    g_signal_connect (btn, "clicked", callback, user_data);
    gtk_box_append (GTK_BOX (box), btn);

    /* Make the whole box clickable via a button overlay */
    GtkWidget *overlay_btn = gtk_button_new ();
    gtk_widget_set_opacity (overlay_btn, 0.0);
    gtk_widget_set_vexpand (overlay_btn, TRUE);
    gtk_widget_set_hexpand (overlay_btn, TRUE);
    g_signal_connect (overlay_btn, "clicked", callback, user_data);

    GtkWidget *overlay = gtk_overlay_new ();
    gtk_overlay_set_child (GTK_OVERLAY (overlay), box);
    gtk_overlay_add_overlay (GTK_OVERLAY (overlay), overlay_btn);

    return overlay;
}

/* ── Public: dashboard_refresh ──────────────────────────────── */

void
dashboard_refresh (EvChargingAppWindow *win)
{
    DashboardData *data = g_object_get_data (G_OBJECT (
        ev_charging_app_window_get_stack (win)), "dashboard-data");
    if (data == NULL)
        return;

    User *user = ev_charging_app_window_get_current_user (win);
    if (user != NULL)
    {
        g_autofree char *welcome = g_strdup_printf ("欢迎，%s (手机号: %s)",
                                                     user->username, user->phone);
        gtk_label_set_text (GTK_LABEL (data->welcome_label), welcome);
    }

    /* Refresh vehicle info */
    Vehicle *current_v = ev_charging_app_window_get_current_vehicle (win);
    if (current_v == NULL && user != NULL)
    {
        /* Try to load current vehicle from DB */
        GPtrArray *vehicles = comm_get_vehicles (user->phone);
        if (vehicles != NULL && vehicles->len > 0)
        {
            for (guint i = 0; i < vehicles->len; i++)
            {
                Vehicle *v = g_ptr_array_index (vehicles, i);
                if (v->is_current)
                {
                    current_v = g_memdup2 (v, sizeof (Vehicle));
                    ev_charging_app_window_set_current_vehicle (win, current_v);
                    break;
                }
            }
        }
        g_ptr_array_free (vehicles, TRUE);
    }

    if (current_v != NULL)
    {
        gtk_label_set_text (GTK_LABEL (data->plate_label), current_v->plate_number);
        g_autofree char *battery = g_strdup_printf ("电量: %.1f%% (%.1f kWh)",
            current_v->battery_percent, current_v->battery_level);
        gtk_label_set_text (GTK_LABEL (data->battery_label), battery);
        g_autofree char *range = g_strdup_printf ("预估续航: %.0f km",
            calculate_range (current_v));
        gtk_label_set_text (GTK_LABEL (data->range_label), range);
        gtk_widget_set_visible (data->vehicle_card, TRUE);
    }
    else
    {
        gtk_widget_set_visible (data->vehicle_card, FALSE);
    }
}

/* ── Public: dashboard_page_new ─────────────────────────────── */

GtkWidget *
dashboard_page_new (EvChargingAppWindow *win)
{
    DashboardData *data = g_new0 (DashboardData, 1);
    data->win = win;

    GtkWidget *scroll = gtk_scrolled_window_new ();
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroll),
                                     GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

    GtkWidget *main_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_start (main_box, 24);
    gtk_widget_set_margin_end (main_box, 24);
    gtk_widget_set_margin_top (main_box, 24);
    gtk_widget_set_margin_bottom (main_box, 24);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroll), main_box);

    /* ── Welcome label ──────────────────────────────────────── */
    data->welcome_label = gtk_label_new ("欢迎使用新能源汽车自动充电系统");
    gtk_widget_add_css_class (data->welcome_label, "welcome-label");
    gtk_widget_set_halign (data->welcome_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (main_box), data->welcome_label);

    /* ── Vehicle summary card ───────────────────────────────── */
    data->vehicle_card = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class (data->vehicle_card, "dashboard-card");
    gtk_widget_set_halign (data->vehicle_card, GTK_ALIGN_FILL);

    GtkWidget *card_title = gtk_label_new ("当前车辆");
    gtk_widget_add_css_class (card_title, "dashboard-card-title");
    gtk_widget_set_halign (card_title, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (data->vehicle_card), card_title);

    data->plate_label = gtk_label_new ("-");
    gtk_widget_add_css_class (data->plate_label, "dashboard-card-value");
    gtk_widget_set_halign (data->plate_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (data->vehicle_card), data->plate_label);

    data->battery_label = gtk_label_new ("电量: -");
    gtk_widget_add_css_class (data->battery_label, "dashboard-card-detail");
    gtk_widget_set_halign (data->battery_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (data->vehicle_card), data->battery_label);

    data->range_label = gtk_label_new ("预估续航: -");
    gtk_widget_add_css_class (data->range_label, "dashboard-card-detail");
    gtk_widget_set_halign (data->range_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (data->vehicle_card), data->range_label);

    gtk_box_append (GTK_BOX (main_box), data->vehicle_card);

    /* ── Feature grid ───────────────────────────────────────── */
    GtkWidget *feature_title = gtk_label_new ("功能导航");
    gtk_widget_add_css_class (feature_title, "section-title");
    gtk_widget_set_halign (feature_title, GTK_ALIGN_START);
    gtk_widget_set_margin_top (feature_title, 8);
    gtk_box_append (GTK_BOX (main_box), feature_title);

    GtkWidget *grid = gtk_grid_new ();
    gtk_grid_set_row_spacing (GTK_GRID (grid), 16);
    gtk_grid_set_column_spacing (GTK_GRID (grid), 16);
    gtk_grid_set_row_homogeneous (GTK_GRID (grid), TRUE);
    gtk_grid_set_column_homogeneous (GTK_GRID (grid), TRUE);

    /* Row 1 */
    gtk_grid_attach (GTK_GRID (grid),
        build_feature_button ("车辆管理", "🚗", "绑定和管理您的车辆", TRUE,
                              G_CALLBACK (on_vehicle_btn_clicked), data),
        0, 0, 1, 1);
    gtk_grid_attach (GTK_GRID (grid),
        build_feature_button ("路径规划", "🗺️", "规划行程，查看沿途充电桩", FALSE,
                              G_CALLBACK (on_route_btn_clicked), data),
        1, 0, 1, 1);

    /* Row 2 */
    gtk_grid_attach (GTK_GRID (grid),
        build_feature_button ("充电模拟", "⚡", "模拟充电/换电过程", FALSE,
                              G_CALLBACK (on_charging_btn_clicked), data),
        0, 1, 1, 1);
    gtk_grid_attach (GTK_GRID (grid),
        build_feature_button ("电池状态", "🔋", "查看电池状态和续航预测", FALSE,
                              G_CALLBACK (on_battery_btn_clicked), data),
        1, 1, 1, 1);

    gtk_box_append (GTK_BOX (main_box), grid);

    /* ── Logout button ──────────────────────────────────────── */
    GtkWidget *logout_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign (logout_box, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top (logout_box, 24);

    GtkWidget *logout_btn = gtk_button_new_with_label ("退出登录");
    gtk_widget_add_css_class (logout_btn, "action-button-danger");
    g_signal_connect (logout_btn, "clicked", G_CALLBACK (on_logout_clicked), data);
    gtk_box_append (GTK_BOX (logout_box), logout_btn);

    gtk_box_append (GTK_BOX (main_box), logout_box);

    /* Store DashboardData on the stack widget for retrieval */
    g_object_set_data_full (G_OBJECT (ev_charging_app_window_get_stack (win)),
                            "dashboard-data", data, g_free);

    return scroll;
}