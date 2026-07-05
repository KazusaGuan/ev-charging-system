#include "vehicle.h"
#include "appwin.h"
#include "communication.h"
#include "models.h"

#include <string.h>

/* ── Internal data ──────────────────────────────────────────── */

typedef struct {
    EvChargingAppWindow *win;
    GtkWidget *list_box;        /* GtkListBox for vehicle list */
    GtkWidget *current_card;    /* Current vehicle highlight card */
    GtkWidget *current_plate;   /* Current vehicle plate label */
    GtkWidget *current_model;   /* Current vehicle model label */
    GtkWidget *empty_label;     /* Shown when no vehicles */
    GtkWidget *back_btn;        /* Back to dashboard */
} VehicleData;

/* ── Callback: set current vehicle ──────────────────────────── */

static void
on_set_current_clicked (GtkButton *btn, gpointer user_data)
{
    VehicleData *vdata = (VehicleData *) user_data;
    const char *plate = g_object_get_data (G_OBJECT (btn), "vehicle-plate");
    User *user = ev_charging_app_window_get_current_user (vdata->win);

    if (plate == NULL || user == NULL)
        return;

    if (comm_set_current_vehicle (plate, user->phone))
    {
        /* Reload current vehicle */
        Vehicle *v = comm_get_vehicle_info (plate);
        if (v != NULL)
        {
            ev_charging_app_window_set_current_vehicle (vdata->win, v);
            g_free (v);
        }
        vehicle_page_refresh (vdata->win);
        ev_charging_app_window_show_message (vdata->win, "已切换当前车辆");
    }
}

/* ── Callback: unbind vehicle ───────────────────────────────── */

static void
on_unbind_clicked (GtkButton *btn, gpointer user_data)
{
    VehicleData *vdata = (VehicleData *) user_data;
    const char *plate = g_object_get_data (G_OBJECT (btn), "vehicle-plate");

    if (plate == NULL)
        return;

    if (comm_remove_vehicle (plate))
    {
        Vehicle *cur = ev_charging_app_window_get_current_vehicle (vdata->win);
        if (cur != NULL && g_strcmp0 (cur->plate_number, plate) == 0)
            ev_charging_app_window_set_current_vehicle (vdata->win, NULL);

        vehicle_page_refresh (vdata->win);
        ev_charging_app_window_show_message (vdata->win, "车辆已解绑");
    }
    else
    {
        ev_charging_app_window_show_message (vdata->win, "解绑失败");
    }
}

/* ── Callback: add vehicle confirm ──────────────────────────── */

static void
on_add_vehicle_confirm (GtkButton *b, gpointer user_data)
{
    (void) user_data;
    GtkWidget *dlg = g_object_get_data (G_OBJECT (b), "dialog");
    GtkWidget *ent = g_object_get_data (G_OBJECT (b), "entry");
    VehicleData *vd = g_object_get_data (G_OBJECT (b), "vdata");

    const char *plate = gtk_editable_get_text (GTK_EDITABLE (ent));
    if (plate == NULL || plate[0] == '\0')
    {
        ev_charging_app_window_show_message (vd->win, "车牌号不能为空");
        return;
    }

    User *usr = ev_charging_app_window_get_current_user (vd->win);
    if (usr == NULL)
    {
        gtk_window_destroy (GTK_WINDOW (dlg));
        return;
    }

    if (comm_add_vehicle (usr->phone, plate))
    {
        ev_charging_app_window_show_message (vd->win, "车辆添加成功");
        vehicle_page_refresh (vd->win);
        gtk_window_destroy (GTK_WINDOW (dlg));
    }
    else
    {
        ev_charging_app_window_show_message (vd->win, "添加失败，车辆可能已绑定");
    }
}

/* ── Callback: add vehicle dialog ───────────────────────────── */

static void
on_add_vehicle_clicked (GtkButton *btn, gpointer user_data)
{
    VehicleData *vdata = (VehicleData *) user_data;
    User *user = ev_charging_app_window_get_current_user (vdata->win);

    if (user == NULL)
        return;

    /* Create a dialog for plate input */
    GtkWidget *dialog = gtk_window_new ();
    gtk_window_set_title (GTK_WINDOW (dialog), "添加车辆");
    gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
    gtk_window_set_transient_for (GTK_WINDOW (dialog),
        GTK_WINDOW (gtk_widget_get_root (GTK_WIDGET (btn))));
    gtk_window_set_default_size (GTK_WINDOW (dialog), 350, 200);

    GtkWidget *content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start (content, 24);
    gtk_widget_set_margin_end (content, 24);
    gtk_widget_set_margin_top (content, 24);
    gtk_widget_set_margin_bottom (content, 24);
    gtk_window_set_child (GTK_WINDOW (dialog), content);

    GtkWidget *label = gtk_label_new ("请输入车牌号");
    gtk_box_append (GTK_BOX (content), label);

    GtkWidget *entry = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (entry), "例如: 京A12345");
    gtk_widget_add_css_class (entry, "login-entry");
    gtk_box_append (GTK_BOX (content), entry);

    GtkWidget *btn_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign (btn_box, GTK_ALIGN_END);

    GtkWidget *cancel_btn = gtk_button_new_with_label ("取消");
    g_signal_connect_swapped (cancel_btn, "clicked",
                              G_CALLBACK (gtk_window_destroy), dialog);
    gtk_box_append (GTK_BOX (btn_box), cancel_btn);

    GtkWidget *confirm_btn = gtk_button_new_with_label ("确定");
    gtk_widget_add_css_class (confirm_btn, "login-button");
    gtk_box_append (GTK_BOX (btn_box), confirm_btn);
    gtk_box_append (GTK_BOX (content), btn_box);

    /* Store references for callback */
    g_object_set_data (G_OBJECT (confirm_btn), "dialog", dialog);
    g_object_set_data (G_OBJECT (confirm_btn), "entry", entry);
    g_object_set_data (G_OBJECT (confirm_btn), "vdata", vdata);

    /* Confirm callback */
    g_signal_connect (confirm_btn, "clicked",
                      G_CALLBACK (on_add_vehicle_confirm), NULL);

    gtk_window_present (GTK_WINDOW (dialog));
}

/* ── Callback: back to dashboard ────────────────────────────── */

static void
on_back_clicked (GtkButton *btn, gpointer user_data)
{
    VehicleData *vdata = (VehicleData *) user_data;
    ev_charging_app_window_switch_page (vdata->win, "dashboard");
}

/* ── Build a vehicle row ────────────────────────────────────── */

static GtkWidget *
build_vehicle_row (VehicleData *vdata, Vehicle *v, gboolean is_current)
{
    GtkWidget *row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_add_css_class (row, "vehicle-row");
    gtk_widget_set_margin_start (row, 12);
    gtk_widget_set_margin_end (row, 12);
    gtk_widget_set_margin_top (row, 8);
    gtk_widget_set_margin_bottom (row, 8);

    /* Info */
    GtkWidget *info_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand (info_box, TRUE);

    GtkWidget *plate_label = gtk_label_new (v->plate_number);
    gtk_widget_add_css_class (plate_label, "vehicle-plate");
    gtk_widget_set_halign (plate_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (info_box), plate_label);

    GtkWidget *model_label = gtk_label_new (
        g_strdup_printf ("%s %s | 电量: %.0f%%", v->brand, v->model, v->battery_percent));
    gtk_widget_add_css_class (model_label, "vehicle-model");
    gtk_widget_set_halign (model_label, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (info_box), model_label);

    gtk_box_append (GTK_BOX (row), info_box);

    /* Buttons */
    if (!is_current)
    {
        GtkWidget *set_btn = gtk_button_new_with_label ("设为当前");
        gtk_widget_add_css_class (set_btn, "action-button");
        g_object_set_data_full (G_OBJECT (set_btn), "vehicle-plate",
                                g_strdup (v->plate_number), g_free);
        g_signal_connect (set_btn, "clicked",
                          G_CALLBACK (on_set_current_clicked), vdata);
        gtk_box_append (GTK_BOX (row), set_btn);
    }
    else
    {
        GtkWidget *cur_label = gtk_label_new ("当前使用");
        gtk_widget_add_css_class (cur_label, "current-badge");
        gtk_box_append (GTK_BOX (row), cur_label);
    }

    GtkWidget *unbind_btn = gtk_button_new_with_label ("解绑");
    gtk_widget_add_css_class (unbind_btn, "action-button-danger");
    g_object_set_data_full (G_OBJECT (unbind_btn), "vehicle-plate",
                            g_strdup (v->plate_number), g_free);
    g_signal_connect (unbind_btn, "clicked",
                      G_CALLBACK (on_unbind_clicked), vdata);
    gtk_box_append (GTK_BOX (row), unbind_btn);

    return row;
}

/* ── Public: vehicle_page_refresh ───────────────────────────── */

void
vehicle_page_refresh (EvChargingAppWindow *win)
{
    VehicleData *vdata = g_object_get_data (G_OBJECT (
        ev_charging_app_window_get_stack (win)), "vehicle-data");
    if (vdata == NULL)
        return;

    User *user = ev_charging_app_window_get_current_user (win);
    if (user == NULL)
        return;

    /* Clear existing list */
    GtkWidget *child;
    while ((child = gtk_widget_get_first_child (vdata->list_box)) != NULL)
        gtk_list_box_remove (GTK_LIST_BOX (vdata->list_box), child);

    /* Load vehicles */
    GPtrArray *vehicles = comm_get_vehicles (user->phone);
    if (vehicles == NULL || vehicles->len == 0)
    {
        gtk_widget_set_visible (vdata->empty_label, TRUE);
        gtk_widget_set_visible (vdata->current_card, FALSE);
    }
    else
    {
        gtk_widget_set_visible (vdata->empty_label, FALSE);

        for (guint i = 0; i < vehicles->len; i++)
        {
            Vehicle *v = g_ptr_array_index (vehicles, i);
            GtkWidget *row = build_vehicle_row (vdata, v, v->is_current);
            gtk_list_box_append (GTK_LIST_BOX (vdata->list_box), row);
        }

        /* Update current vehicle card */
        Vehicle *cur = ev_charging_app_window_get_current_vehicle (win);
        if (cur != NULL)
        {
            gtk_label_set_text (GTK_LABEL (vdata->current_plate), cur->plate_number);
            g_autofree char *model = g_strdup_printf ("%s %s", cur->brand, cur->model);
            gtk_label_set_text (GTK_LABEL (vdata->current_model), model);
            gtk_widget_set_visible (vdata->current_card, TRUE);
        }
        else
        {
            gtk_widget_set_visible (vdata->current_card, FALSE);
        }
    }

    g_ptr_array_free (vehicles, TRUE);
}

/* ── Public: vehicle_page_new ───────────────────────────────── */

GtkWidget *
vehicle_page_new (EvChargingAppWindow *win)
{
    VehicleData *vdata = g_new0 (VehicleData, 1);
    vdata->win = win;

    GtkWidget *scroll = gtk_scrolled_window_new ();
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroll),
                                     GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

    GtkWidget *main_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_set_margin_start (main_box, 24);
    gtk_widget_set_margin_end (main_box, 24);
    gtk_widget_set_margin_top (main_box, 24);
    gtk_widget_set_margin_bottom (main_box, 24);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroll), main_box);

    /* ── Title ──────────────────────────────────────────────── */
    GtkWidget *title = gtk_label_new ("我的车辆");
    gtk_widget_add_css_class (title, "section-title");
    gtk_widget_set_halign (title, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (main_box), title);

    /* ── Current vehicle card ───────────────────────────────── */
    vdata->current_card = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class (vdata->current_card, "dashboard-card");
    gtk_widget_add_css_class (vdata->current_card, "current-vehicle-card");
    gtk_widget_set_halign (vdata->current_card, GTK_ALIGN_FILL);

    GtkWidget *card_title = gtk_label_new ("当前使用车辆");
    gtk_widget_add_css_class (card_title, "dashboard-card-title");
    gtk_widget_set_halign (card_title, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (vdata->current_card), card_title);

    vdata->current_plate = gtk_label_new ("-");
    gtk_widget_add_css_class (vdata->current_plate, "dashboard-card-value");
    gtk_widget_set_halign (vdata->current_plate, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (vdata->current_card), vdata->current_plate);

    vdata->current_model = gtk_label_new ("-");
    gtk_widget_add_css_class (vdata->current_model, "dashboard-card-detail");
    gtk_widget_set_halign (vdata->current_model, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (vdata->current_card), vdata->current_model);

    gtk_box_append (GTK_BOX (main_box), vdata->current_card);

    /* ── Vehicle list section ───────────────────────────────── */
    GtkWidget *list_title = gtk_label_new ("已绑定车辆");
    gtk_widget_add_css_class (list_title, "section-title");
    gtk_widget_set_halign (list_title, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (main_box), list_title);

    vdata->list_box = gtk_list_box_new ();
    gtk_list_box_set_selection_mode (GTK_LIST_BOX (vdata->list_box), GTK_SELECTION_NONE);
    gtk_widget_add_css_class (vdata->list_box, "vehicle-list");
    gtk_box_append (GTK_BOX (main_box), vdata->list_box);

    /* Empty state */
    vdata->empty_label = gtk_label_new ("暂无绑定车辆，请点击下方按钮添加");
    gtk_widget_add_css_class (vdata->empty_label, "empty-label");
    gtk_widget_set_margin_top (vdata->empty_label, 16);
    gtk_widget_set_margin_bottom (vdata->empty_label, 16);
    gtk_widget_set_visible (vdata->empty_label, FALSE);
    gtk_box_append (GTK_BOX (main_box), vdata->empty_label);

    /* ── Add vehicle button ─────────────────────────────────── */
    GtkWidget *add_btn = gtk_button_new_with_label ("+ 添加车辆");
    gtk_widget_add_css_class (add_btn, "login-button");
    gtk_widget_set_halign (add_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top (add_btn, 8);
    g_signal_connect (add_btn, "clicked", G_CALLBACK (on_add_vehicle_clicked), vdata);
    gtk_box_append (GTK_BOX (main_box), add_btn);

    /* ── Back button ────────────────────────────────────────── */
    vdata->back_btn = gtk_button_new_with_label ("返回仪表盘");
    gtk_widget_add_css_class (vdata->back_btn, "link-button");
    gtk_widget_set_halign (vdata->back_btn, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top (vdata->back_btn, 8);
    g_signal_connect (vdata->back_btn, "clicked", G_CALLBACK (on_back_clicked), vdata);
    gtk_box_append (GTK_BOX (main_box), vdata->back_btn);

    /* Store VehicleData */
    g_object_set_data_full (G_OBJECT (ev_charging_app_window_get_stack (win)),
                            "vehicle-data", vdata, g_free);

    return scroll;
}