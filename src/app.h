#pragma once

#include <gtk/gtk.h>

#define EV_CHARGING_TYPE_APP (ev_charging_app_get_type ())
G_DECLARE_FINAL_TYPE (EvChargingApp, ev_charging_app, EV_CHARGING, APP, GtkApplication)

/**
 * ev_charging_app_new:
 *
 * 创建 EvChargingApp 实例。
 * 设置 application-id 和 flags。
 * 返回新创建的应用实例。
 */
EvChargingApp *ev_charging_app_new (void);