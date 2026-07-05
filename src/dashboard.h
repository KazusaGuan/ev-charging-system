#pragma once

#include <gtk/gtk.h>

/* Forward declaration */
typedef struct _EvChargingAppWindow EvChargingAppWindow;

/**
 * dashboard_page_new:
 * @win: 主窗口
 *
 * 构建仪表盘主界面。
 * 显示当前车辆概要、功能入口网格、欢迎信息。
 * 返回页面的根控件。
 */
GtkWidget *dashboard_page_new (EvChargingAppWindow *win);

/**
 * dashboard_refresh:
 * @win: 主窗口
 *
 * 刷新仪表盘上的车辆概要信息。
 * 每次切换到仪表盘页面时调用。
 */
void dashboard_refresh (EvChargingAppWindow *win);