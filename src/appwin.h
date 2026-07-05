#pragma once

#include "app.h"
#include "models.h"

#define EV_CHARGING_TYPE_APP_WINDOW (ev_charging_app_window_get_type ())
G_DECLARE_FINAL_TYPE (EvChargingAppWindow, ev_charging_app_window,
                      EV_CHARGING, APP_WINDOW, GtkApplicationWindow)

/**
 * ev_charging_app_window_new:
 * @app: 关联的 EvChargingApp 实例
 *
 * 创建主窗口实例。
 * 返回新创建的窗口。
 */
EvChargingAppWindow *ev_charging_app_window_new (EvChargingApp *app);

/* ── Stack & page switching ─────────────────────────────────── */

/**
 * ev_charging_app_window_get_stack:
 * @win: 主窗口
 *
 * 获取 GtkStack 页面容器。
 * 返回 GtkStack 控件指针。
 */
GtkWidget *ev_charging_app_window_get_stack (EvChargingAppWindow *win);

/**
 * ev_charging_app_window_switch_page:
 * @win: 主窗口
 * @name: 页面名称 ("login", "dashboard", "vehicle")
 *
 * 切换到指定页面，并自动触发对应页面的数据刷新。
 */
void ev_charging_app_window_switch_page (EvChargingAppWindow *win,
                                          const char *name);

/* ── User state ─────────────────────────────────────────────── */

/**
 * ev_charging_app_window_get_current_user:
 * @win: 主窗口
 *
 * 获取当前登录用户。
 * 返回 User 指针（内部数据，不可释放），未登录返回 NULL。
 */
User *ev_charging_app_window_get_current_user (EvChargingAppWindow *win);

/**
 * ev_charging_app_window_set_current_user:
 * @win: 主窗口
 * @user: 要设置的用户（传入 NULL 清除）
 *
 * 设置当前登录用户。内部会复制用户数据。
 */
void ev_charging_app_window_set_current_user (EvChargingAppWindow *win,
                                               User *user);

/* ── Vehicle state ──────────────────────────────────────────── */

/**
 * ev_charging_app_window_get_current_vehicle:
 * @win: 主窗口
 *
 * 获取当前选中车辆。
 * 返回 Vehicle 指针（内部数据，不可释放），无车辆返回 NULL。
 */
Vehicle *ev_charging_app_window_get_current_vehicle (EvChargingAppWindow *win);

/**
 * ev_charging_app_window_set_current_vehicle:
 * @win: 主窗口
 * @vehicle: 要设置的车辆（传入 NULL 清除）
 *
 * 设置当前选中车辆。内部会复制车辆数据。
 */
void ev_charging_app_window_set_current_vehicle (EvChargingAppWindow *win,
                                                  Vehicle *vehicle);

/* ── Message ────────────────────────────────────────────────── */

/**
 * ev_charging_app_window_show_message:
 * @win: 主窗口
 * @msg: 提示消息
 *
 * 在状态栏显示全局提示消息。
 */
void ev_charging_app_window_show_message (EvChargingAppWindow *win,
                                           const char *msg);