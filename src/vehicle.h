#pragma once

#include <gtk/gtk.h>

/* Forward declaration */
typedef struct _EvChargingAppWindow EvChargingAppWindow;

/**
 * vehicle_page_new:
 * @win: 主窗口
 *
 * 构建车辆管理页面。
 * 显示当前车辆高亮卡片、已绑定车辆列表、添加/解绑操作。
 * 返回页面的根控件。
 */
GtkWidget *vehicle_page_new (EvChargingAppWindow *win);

/**
 * vehicle_page_refresh:
 * @win: 主窗口
 *
 * 刷新车辆列表和当前车辆信息。
 * 每次切换到车辆管理页面时调用。
 */
void vehicle_page_refresh (EvChargingAppWindow *win);