#pragma once

#include <gtk/gtk.h>

/* Forward declaration */
typedef struct _EvChargingAppWindow EvChargingAppWindow;

/**
 * login_page_new:
 * @win: 主窗口
 *
 * 构建登录/注册/找回密码的复合页面。
 * 内部使用 GtkStack 管理三个子页面（login_form, register_form, recovery_form）。
 * 返回页面的根控件。
 */
GtkWidget *login_page_new (EvChargingAppWindow *win);