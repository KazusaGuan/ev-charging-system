#include "login.h"
#include "appwin.h"
#include "communication.h"
#include "database.h"
#include "models.h"

#include <string.h>

/* ── Internal data ──────────────────────────────────────────── */

typedef struct {
    EvChargingAppWindow *win;
    GtkWidget *inner_stack;

    /* ── Login form widgets ─────────────────────────────────── */
    GtkWidget *login_phone;
    GtkWidget *login_pass;
    GtkWidget *login_msg;

    /* ── Register form widgets ──────────────────────────────── */
    GtkWidget *reg_phone;
    GtkWidget *reg_code;
    GtkWidget *reg_username;
    GtkWidget *reg_pass;
    GtkWidget *reg_confirm;
    GtkWidget *reg_msg;

    /* ── Recovery form widgets ──────────────────────────────── */
    GtkWidget *rec_phone;
    GtkWidget *rec_code;
    GtkWidget *rec_new_pass;
    GtkWidget *rec_msg;

    char *current_code;
} LoginData;

/* ── Helper: show message to a label ────────────────────────── */

static void
show_msg_label (GtkWidget *label, const char *msg, gboolean is_error)
{
    gtk_label_set_text (GTK_LABEL (label), msg);
    if (is_error)
        gtk_widget_add_css_class (label, "error-label");
    else
        gtk_widget_remove_css_class (label, "error-label");
}

/* ── Login callback ─────────────────────────────────────────── */

static void
on_login_clicked (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;

    const char *phone = gtk_editable_get_text (GTK_EDITABLE (data->login_phone));
    const char *pass  = gtk_editable_get_text (GTK_EDITABLE (data->login_pass));

    if (!validate_phone (phone))
    {
        show_msg_label (data->login_msg, "请输入正确的11位手机号", TRUE);
        return;
    }
    if (!validate_password (pass))
    {
        show_msg_label (data->login_msg, "密码长度至少为6位", TRUE);
        return;
    }

    User *user = comm_user_login (phone, pass);
    if (user != NULL)
    {
        ev_charging_app_window_set_current_user (data->win, user);
        ev_charging_app_window_switch_page (data->win, "dashboard");
        g_free (user);
    }
    else
    {
        show_msg_label (data->login_msg, "手机号或密码错误", TRUE);
    }
}

/* ── Register: send verification code ───────────────────────── */

static void
on_send_code_clicked (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;

    const char *phone = gtk_editable_get_text (GTK_EDITABLE (data->reg_phone));
    if (!validate_phone (phone))
    {
        show_msg_label (data->reg_msg, "请输入正确的手机号", TRUE);
        return;
    }

    g_free (data->current_code);
    data->current_code = generate_verification_code ();
    g_autofree char *info = g_strdup_printf ("验证码已发送（模拟）: %s", data->current_code);
    show_msg_label (data->reg_msg, info, FALSE);
}

/* ── Register submit ────────────────────────────────────────── */

static void
on_register_clicked (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;

    const char *phone   = gtk_editable_get_text (GTK_EDITABLE (data->reg_phone));
    const char *code    = gtk_editable_get_text (GTK_EDITABLE (data->reg_code));
    const char *pass    = gtk_editable_get_text (GTK_EDITABLE (data->reg_pass));
    const char *confirm = gtk_editable_get_text (GTK_EDITABLE (data->reg_confirm));
    const char *username = gtk_editable_get_text (GTK_EDITABLE (data->reg_username));

    if (g_strcmp0 (username, "") == 0)
    {
        show_msg_label (data->reg_msg, "请输入用户名", TRUE);
        return;
    }

    if (!validate_phone (phone))
    {
        show_msg_label (data->reg_msg, "请输入正确的手机号", TRUE);
        return;
    }
    if (data->current_code == NULL || g_strcmp0 (code, data->current_code) != 0)
    {
        show_msg_label (data->reg_msg, "验证码错误", TRUE);
        return;
    }
    if (!validate_password (pass))
    {
        show_msg_label (data->reg_msg, "密码长度至少为6位", TRUE);
        return;
    }
    if (g_strcmp0 (pass, confirm) != 0)
    {
        show_msg_label (data->reg_msg, "两次密码输入不一致", TRUE);
        return;
    }

    if (comm_user_register (phone, pass, "用户"))
    {
        show_msg_label (data->reg_msg, "注册成功！请登录", FALSE);
        gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "login_form");
    }
    else
    {
        show_msg_label (data->reg_msg, "注册失败，请稍后重试", TRUE);
    }
}

/* ── Send recovery code ─────────────────────────────────────── */

static void
on_send_recovery_code_clicked (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;

    const char *phone = gtk_editable_get_text (GTK_EDITABLE (data->rec_phone));
    if (!validate_phone (phone))
    {
        show_msg_label (data->rec_msg, "请输入正确的手机号", TRUE);
        return;
    }

    /* Check if user exists */
    User *user = db_find_user_by_phone (phone);
    if (user == NULL)
    {
        show_msg_label (data->rec_msg, "该手机号未注册", TRUE);
        return;
    }
    g_free (user);

    g_free (data->current_code);
    data->current_code = generate_verification_code ();
    g_autofree char *info = g_strdup_printf ("验证码已发送（模拟）: %s", data->current_code);
    show_msg_label (data->rec_msg, info, FALSE);
}

/* ── Password recovery ──────────────────────────────────────── */

static void
on_recovery_clicked (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;

    const char *phone    = gtk_editable_get_text (GTK_EDITABLE (data->rec_phone));
    const char *code     = gtk_editable_get_text (GTK_EDITABLE (data->rec_code));
    const char *new_pass = gtk_editable_get_text (GTK_EDITABLE (data->rec_new_pass));

    if (!validate_phone (phone))
    {
        show_msg_label (data->rec_msg, "请输入正确的手机号", TRUE);
        return;
    }
    if (data->current_code == NULL || g_strcmp0 (code, data->current_code) != 0)
    {
        show_msg_label (data->rec_msg, "验证码错误", TRUE);
        return;
    }
    if (!validate_password (new_pass))
    {
        show_msg_label (data->rec_msg, "新密码长度至少为6位", TRUE);
        return;
    }

    if (comm_user_update_password (phone, new_pass))
    {
        show_msg_label (data->rec_msg, "密码重置成功！请登录", FALSE);
        gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "login_form");
    }
    else
    {
        show_msg_label (data->rec_msg, "重置失败，该手机号未注册", TRUE);
    }
}

/* ── Navigation helpers ─────────────────────────────────────── */

static void
on_switch_to_register (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;
    show_msg_label (data->reg_msg, "", FALSE);
    gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "register_form");
}

static void
on_switch_to_recovery (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;
    show_msg_label (data->rec_msg, "", FALSE);
    gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "recovery_form");
}

static void
on_switch_to_login (GtkButton *btn, gpointer user_data)
{
    (void) btn;
    LoginData *data = (LoginData *) user_data;
    show_msg_label (data->login_msg, "", FALSE);
    gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "login_form");
}

/* ── Build login form ───────────────────────────────────────── */

static GtkWidget *
build_login_form (LoginData *data)
{
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start (box, 48);
    gtk_widget_set_margin_end (box, 48);
    gtk_widget_set_margin_top (box, 48);
    gtk_widget_set_valign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request (box, 400, -1);

    GtkWidget *title = gtk_label_new ("新能源汽车自动充电系统");
    gtk_widget_add_css_class (title, "login-title");
    gtk_box_append (GTK_BOX (box), title);

    GtkWidget *subtitle = gtk_label_new ("用户登录");
    gtk_widget_add_css_class (subtitle, "login-subtitle");
    gtk_box_append (GTK_BOX (box), subtitle);

    data->login_phone = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->login_phone), "手机号");
    gtk_entry_set_max_length (GTK_ENTRY (data->login_phone), 11);
    gtk_widget_add_css_class (data->login_phone, "login-entry");
    gtk_box_append (GTK_BOX (box), data->login_phone);

    data->login_pass = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->login_pass), "密码");
    gtk_entry_set_visibility (GTK_ENTRY (data->login_pass), FALSE);
    gtk_widget_add_css_class (data->login_pass, "login-entry");
    gtk_box_append (GTK_BOX (box), data->login_pass);

    GtkWidget *login_btn = gtk_button_new_with_label ("登 录");
    gtk_widget_add_css_class (login_btn, "login-button");
    g_signal_connect (login_btn, "clicked", G_CALLBACK (on_login_clicked), data);
    gtk_box_append (GTK_BOX (box), login_btn);

    GtkWidget *link_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_set_halign (link_box, GTK_ALIGN_CENTER);

    GtkWidget *reg_link = gtk_button_new_with_label ("注册新账号");
    gtk_widget_add_css_class (reg_link, "link-button");
    g_signal_connect (reg_link, "clicked", G_CALLBACK (on_switch_to_register), data);
    gtk_box_append (GTK_BOX (link_box), reg_link);

    GtkWidget *rec_link = gtk_button_new_with_label ("忘记密码");
    gtk_widget_add_css_class (rec_link, "link-button");
    g_signal_connect (rec_link, "clicked", G_CALLBACK (on_switch_to_recovery), data);
    gtk_box_append (GTK_BOX (link_box), rec_link);

    gtk_box_append (GTK_BOX (box), link_box);

    data->login_msg = gtk_label_new ("");
    gtk_widget_set_margin_top (data->login_msg, 8);
    gtk_box_append (GTK_BOX (box), data->login_msg);

    return box;
}

/* ── Build register form ────────────────────────────────────── */

static GtkWidget *
build_register_form (LoginData *data)
{
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start (box, 48);
    gtk_widget_set_margin_end (box, 48);
    gtk_widget_set_margin_top (box, 48);
    gtk_widget_set_valign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request (box, 400, -1);

    GtkWidget *title = gtk_label_new ("注册新账号");
    gtk_widget_add_css_class (title, "login-title");
    gtk_box_append (GTK_BOX (box), title);

    data->reg_phone = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->reg_phone), "手机号");
    gtk_entry_set_max_length (GTK_ENTRY (data->reg_phone), 11);
    gtk_widget_add_css_class (data->reg_phone, "login-entry");
    gtk_box_append (GTK_BOX (box), data->reg_phone);

    data->reg_username = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->reg_username), "用户名");
    gtk_entry_set_max_length (GTK_ENTRY (data->reg_username), 64);
    gtk_widget_add_css_class (data->reg_username, "login-entry");
    gtk_box_append (GTK_BOX (box), data->reg_username);

    GtkWidget *code_btn = gtk_button_new_with_label ("获取验证码");
    gtk_widget_add_css_class (code_btn, "code-button");
    g_signal_connect (code_btn, "clicked", G_CALLBACK (on_send_code_clicked), data);
    gtk_box_append (GTK_BOX (box), code_btn);

    data->reg_code = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->reg_code), "验证码");
    gtk_entry_set_max_length (GTK_ENTRY (data->reg_code), 6);
    gtk_widget_add_css_class (data->reg_code, "login-entry");
    gtk_box_append (GTK_BOX (box), data->reg_code);

    data->reg_pass = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->reg_pass), "密码（至少6位）");
    gtk_entry_set_visibility (GTK_ENTRY (data->reg_pass), FALSE);
    gtk_widget_add_css_class (data->reg_pass, "login-entry");
    gtk_box_append (GTK_BOX (box), data->reg_pass);

    data->reg_confirm = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->reg_confirm), "确认密码");
    gtk_entry_set_visibility (GTK_ENTRY (data->reg_confirm), FALSE);
    gtk_widget_add_css_class (data->reg_confirm, "login-entry");
    gtk_box_append (GTK_BOX (box), data->reg_confirm);

    GtkWidget *reg_btn = gtk_button_new_with_label ("注 册");
    gtk_widget_add_css_class (reg_btn, "login-button");
    g_signal_connect (reg_btn, "clicked", G_CALLBACK (on_register_clicked), data);
    gtk_box_append (GTK_BOX (box), reg_btn);

    GtkWidget *back_btn = gtk_button_new_with_label ("返回登录");
    gtk_widget_add_css_class (back_btn, "link-button");
    g_signal_connect (back_btn, "clicked", G_CALLBACK (on_switch_to_login), data);
    gtk_box_append (GTK_BOX (box), back_btn);

    data->reg_msg = gtk_label_new ("");
    gtk_widget_set_margin_top (data->reg_msg, 8);
    gtk_box_append (GTK_BOX (box), data->reg_msg);

    return box;
}

/* ── Build password recovery form ───────────────────────────── */

static GtkWidget *
build_recovery_form (LoginData *data)
{
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start (box, 48);
    gtk_widget_set_margin_end (box, 48);
    gtk_widget_set_margin_top (box, 48);
    gtk_widget_set_valign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign (box, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request (box, 400, -1);

    GtkWidget *title = gtk_label_new ("找回密码");
    gtk_widget_add_css_class (title, "login-title");
    gtk_box_append (GTK_BOX (box), title);

    data->rec_phone = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->rec_phone), "手机号");
    gtk_entry_set_max_length (GTK_ENTRY (data->rec_phone), 11);
    gtk_widget_add_css_class (data->rec_phone, "login-entry");
    gtk_box_append (GTK_BOX (box), data->rec_phone);

    GtkWidget *code_btn = gtk_button_new_with_label ("获取验证码");
    gtk_widget_add_css_class (code_btn, "code-button");
    g_signal_connect (code_btn, "clicked", G_CALLBACK (on_send_recovery_code_clicked), data);
    gtk_box_append (GTK_BOX (box), code_btn);

    data->rec_code = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->rec_code), "验证码");
    gtk_entry_set_max_length (GTK_ENTRY (data->rec_code), 6);
    gtk_widget_add_css_class (data->rec_code, "login-entry");
    gtk_box_append (GTK_BOX (box), data->rec_code);

    data->rec_new_pass = gtk_entry_new ();
    gtk_entry_set_placeholder_text (GTK_ENTRY (data->rec_new_pass), "新密码（至少6位）");
    gtk_entry_set_visibility (GTK_ENTRY (data->rec_new_pass), FALSE);
    gtk_widget_add_css_class (data->rec_new_pass, "login-entry");
    gtk_box_append (GTK_BOX (box), data->rec_new_pass);

    GtkWidget *submit_btn = gtk_button_new_with_label ("重置密码");
    gtk_widget_add_css_class (submit_btn, "login-button");
    g_signal_connect (submit_btn, "clicked", G_CALLBACK (on_recovery_clicked), data);
    gtk_box_append (GTK_BOX (box), submit_btn);

    GtkWidget *back_btn = gtk_button_new_with_label ("返回登录");
    gtk_widget_add_css_class (back_btn, "link-button");
    g_signal_connect (back_btn, "clicked", G_CALLBACK (on_switch_to_login), data);
    gtk_box_append (GTK_BOX (box), back_btn);

    data->rec_msg = gtk_label_new ("");
    gtk_widget_set_margin_top (data->rec_msg, 8);
    gtk_box_append (GTK_BOX (box), data->rec_msg);

    return box;
}

/* ── Public: login_page_new ─────────────────────────────────── */

GtkWidget *
login_page_new (EvChargingAppWindow *win)
{
    LoginData *data = g_new0 (LoginData, 1);
    data->win = win;

    data->inner_stack = gtk_stack_new ();
    gtk_stack_set_transition_type (GTK_STACK (data->inner_stack),
                                    GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_widget_set_vexpand (data->inner_stack, TRUE);
    gtk_widget_set_hexpand (data->inner_stack, TRUE);

    GtkWidget *login_form = build_login_form (data);
    gtk_stack_add_named (GTK_STACK (data->inner_stack), login_form, "login_form");

    GtkWidget *register_form = build_register_form (data);
    gtk_stack_add_named (GTK_STACK (data->inner_stack), register_form, "register_form");

    GtkWidget *recovery_form = build_recovery_form (data);
    gtk_stack_add_named (GTK_STACK (data->inner_stack), recovery_form, "recovery_form");

    gtk_stack_set_visible_child_name (GTK_STACK (data->inner_stack), "login_form");

    g_object_set_data_full (G_OBJECT (data->inner_stack), "login-data", data, g_free);

    return data->inner_stack;
}