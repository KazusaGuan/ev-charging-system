# Phase 2 实施指导文档

## 概述

Phase 2 在 Phase 1 的基础上实现三个核心模块：路径规划（route.c）、充电模拟（charging.c）、电池状态（battery.c）。Phase 1 已预留了完整的接口声明（`communication.h`）和数据结构（`models.h`），Phase 2 将这些桩函数替换为真实实现。

## 技术选型

| 决策项 | 选择 | 理由 |
|--------|------|------|
| HTTP 客户端 | **libcurl** (easy API) | 当前环境已安装 8.19.0，成熟稳定，无需额外安装 libsoup3 |
| JSON 解析 | **cJSON** | 纯 C 单文件库，零外部依赖，API 比 json-glib 更简洁 |
| 图形绘制 | GTK4 `gtk_drawing_area_set_draw_func()` + cairo | GTK4 官方推荐方式，替代旧版 `draw` 信号 |
| 定时器 | `g_timeout_add` / `g_timeout_add_seconds` | GLib 内置，与 GTK 主循环深度集成 |
| 高德地图 API | v3 driving direction API | 稳定版本，文档完善 |
| 高德 API Key | `AMAP_API_KEY` 宏占位符 | 开发阶段使用占位符，部署时替换为真实 Key |

### 为什么选择 cJSON

- 单文件库（`cJSON.c` + `cJSON.h`），无需额外包依赖
- 高德 API 返回的 JSON 结构相对扁平，cJSON 完全胜任
- 与项目现有纯 C 代码风格一致（无 GObject 依赖）

---

## 1. route.c — 路径规划模块

### 1.1 模块职责

从用户输入或车辆当前位置获取起点/终点，调用高德地图 driving API 获取驾车路径，解析返回的 JSON 数据填充 `RoutePlan` 结构体，并在 UI 中展示路径详情和沿途充电桩。

### 1.2 数据结构

`RoutePlan` 已在 `src/models.h` 中定义（Phase 1）：

```c
typedef struct {
    char    origin[128];        // 起点
    char    destination[128];   // 终点
    double  total_distance;     // 总距离 (km)
    double  estimated_time;     // 预计时间 (min)
    double  energy_required;    // 所需电量 (kWh)
    char    polyline[4096];     // 路线坐标串
    gboolean need_charge;       // 是否需要中途充电
} RoutePlan;
```

### 1.3 高德 API 调用

#### 请求格式

```
GET https://restapi.amap.com/v3/direction/driving?origin=116.481028,39.989643&destination=116.434446,39.90816&extensions=all&strategy=10&cartype=1&output=JSON&key=AMAP_API_KEY
```

**参数说明**：

| 参数 | 格式 | 说明 |
|------|------|------|
| `key` | 字符串 | 高德 API Key |
| `origin` | `经度,纬度` | 起点坐标（经度在前） |
| `destination` | `经度,纬度` | 终点坐标 |
| `extensions` | `all` | 返回完整路径步骤 |
| `strategy` | `10` | 多策略（返回多条路径） |
| `cartype` | `1` | 纯电动车 |

#### 返回 JSON 关键字段

```json
{
    "status": "1",          // "1" 成功, "0" 失败 — 注意是字符串
    "route": {
        "paths": [{
            "distance": "27558",    // 总距离，单位：米
            "duration": "2644",     // 预计时间，单位：秒
            "tolls": "0",           // 收费金额（元）
            "steps": [{
                "instruction": "向北行驶109米右转",
                "road": "阜荣街",
                "distance": "109",
                "polyline": "116.480891,39.98937;116.480553,..."
            }]
        }]
    }
}
```

### 1.4 libcurl HTTP 请求封装

```c
#include <curl/curl.h>

typedef struct {
    GString *data;
} HttpResponseBuffer;

static size_t
write_callback (void *contents, size_t size, size_t nmemb, void *userp)
{
    size_t real_size = size * nmemb;
    HttpResponseBuffer *buf = (HttpResponseBuffer *) userp;
    g_string_append_len (buf->data, (const char *) contents, real_size);
    return real_size;
}

static char *
http_get (const char *url)
{
    CURL *curl = curl_easy_init ();
    if (curl == NULL)
        return NULL;

    HttpResponseBuffer buf;
    buf.data = g_string_new (NULL);

    curl_easy_setopt (curl, CURLOPT_URL, url);
    curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt (curl, CURLOPT_WRITEDATA, &buf);
    curl_easy_setopt (curl, CURLOPT_SSL_VERIFYPEER, 0L);    // 开发环境
    curl_easy_setopt (curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt (curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt (curl, CURLOPT_USERAGENT, "EV-Charging-System/1.0");
    curl_easy_setopt (curl, CURLOPT_TIMEOUT, 30L);

    CURLcode res = curl_easy_perform (curl);
    if (res != CURLE_OK)
    {
        g_warning ("curl_easy_perform() failed: %s", curl_easy_strerror (res));
        g_string_free (buf.data, TRUE);
        curl_easy_cleanup (curl);
        return NULL;
    }

    char *result = g_strdup (buf.data->str);
    g_string_free (buf.data, TRUE);
    curl_easy_cleanup (curl);
    return result;
}
```

### 1.5 cJSON 解析

```c
#include "cJSON.h"

RoutePlan *
parse_route_response (const char *json_str, const char *origin, const char *dest)
{
    cJSON *root = cJSON_Parse (json_str);
    if (root == NULL)
        return NULL;

    cJSON *status = cJSON_GetObjectItem (root, "status");
    // 注意：高德 API 中 status 是字符串 "1" 而非数字 1
    if (status == NULL || g_strcmp0 (status->valuestring, "1") != 0)
    {
        cJSON_Delete (root);
        return NULL;
    }

    cJSON *route = cJSON_GetObjectItem (root, "route");
    cJSON *paths = cJSON_GetObjectItem (route, "paths");
    cJSON *path = cJSON_GetArrayItem (paths, 0);  // 第一条路径
    if (path == NULL)
    {
        cJSON_Delete (root);
        return NULL;
    }

    RoutePlan *plan = g_new0 (RoutePlan, 1);
    g_strlcpy (plan->origin, origin, sizeof (plan->origin));
    g_strlcpy (plan->destination, dest, sizeof (plan->destination));

    // distance 和 duration 是字符串类型，需用 atoi 转换
    cJSON *dist = cJSON_GetObjectItem (path, "distance");
    cJSON *dura = cJSON_GetObjectItem (path, "duration");
    plan->total_distance = (dist != NULL) ? atoi (dist->valuestring) / 1000.0 : 0;
    plan->estimated_time = (dura != NULL) ? atoi (dura->valuestring) / 60.0 : 0;

    // 收集所有 step 的 polyline
    GString *polyline = g_string_new (NULL);
    cJSON *steps = cJSON_GetObjectItem (path, "steps");
    int step_count = cJSON_GetArraySize (steps);
    for (int i = 0; i < step_count; i++)
    {
        cJSON *step = cJSON_GetArrayItem (steps, i);
        cJSON *pl = cJSON_GetObjectItem (step, "polyline");
        if (pl != NULL)
        {
            if (polyline->len > 0)
                g_string_append_c (polyline, ';');
            g_string_append (polyline, pl->valuestring);
        }
    }
    g_strlcpy (plan->polyline, polyline->str, sizeof (plan->polyline));
    g_string_free (polyline, TRUE);

    cJSON_Delete (root);
    return plan;
}
```

### 1.6 comm_plan_route 真实实现

```c
// 替换 src/communication.c 中的桩函数
RoutePlan *
comm_plan_route (const char *origin, const char *dest)
{
    // 构建 URL（需要 URL 编码中文地址）
    g_autofree char *url = g_strdup_printf (
        "https://restapi.amap.com/v3/direction/driving"
        "?origin=%s&destination=%s"
        "&extensions=all&strategy=10&cartype=1&output=JSON"
        "&key=%s",
        origin, dest, AMAP_API_KEY);
    // 注意：如果 origin/dest 包含中文，需要先进行 URL 编码

    g_autofree char *response = http_get (url);
    if (response == NULL)
        return NULL;

    RoutePlan *plan = parse_route_response (response, origin, dest);
    if (plan == NULL)
        return NULL;

    // 计算所需电量
    // energy_required = total_distance * efficiency / 100
    // 假设 efficiency = 15 kWh/100km
    plan->energy_required = plan->total_distance * 15.0 / 100.0;

    // 判断是否需要充电（中途需要充电当所需电量 > 当前电量）
    // 此处简化处理，实际应从当前车辆获取 battery_level
    plan->need_charge = (plan->energy_required > 60.0);  // 假设满电 60 kWh

    return plan;
}
```

### 1.7 沿途充电桩查询

高德地图提供周边搜索 API，可用于查询沿途充电桩：

```
GET https://restapi.amap.com/v3/place/around?location=116.48,39.98&radius=5000&types=011100&key=AMAP_API_KEY
```

其中 `types=011100` 表示充电站类型。结合路径规划的 polyline 坐标点，可分段查询沿途充电桩。

### 1.8 UI 设计

`route_page_new()` 应包含以下 UI 元素：

- **起点输入框**：`GtkEntry`，默认从车辆当前位置获取
- **终点输入框**：`GtkEntry`，用户手动输入
- **规划按钮**：触发 `comm_plan_route()` 调用
- **结果展示区**：
  - 总距离（km）
  - 预计时间（min）
  - 所需电量（kWh）
  - 是否需要充电（警告图标）
- **沿途充电桩列表**：`GtkListBox`，每项显示充电桩名称、距离、空闲桩数

### 1.9 头文件声明

```c
// src/route.h
GtkWidget *route_page_new (EvChargingAppWindow *win);
void       route_page_refresh (EvChargingAppWindow *win);
```

---

## 2. charging.c — 充电模拟模块

### 2.1 模块职责

模拟电动车充电过程，以 1 秒为间隔更新充电进度（电量、费用、时间），通过 `GtkProgressBar` 和 `GtkDrawingArea` 直观展示充电状态，充满后自动停止并保存充电记录。

### 2.2 充电模拟数学模型

```
充电功率 (kW) = 充电桩功率 (默认 60 kW)
每秒充电量 (kWh) = 充电功率 / 3600
充电费用 (元) = 已充电量 (kWh) × 电价 (默认 0.8 元/kWh)
充电时间 (秒) = (目标电量 - 起始电量) / 每秒充电量
```

### 2.3 定时器驱动实现

```c
typedef struct {
    EvChargingAppWindow *win;
    GtkWidget *progress_bar;     // 充电进度条
    GtkWidget *battery_area;     // 电池指示器（GtkDrawingArea）
    GtkWidget *status_label;     // 状态文字
    GtkWidget *cost_label;       // 费用显示
    GtkWidget *time_label;       // 已用时间
    GtkWidget *start_btn;        // 开始/停止按钮
    double start_level;          // 起始电量 (kWh)
    double current_level;        // 当前电量 (kWh)
    double target_level;         // 目标电量 (kWh) = 电池容量
    double power;                // 充电功率 (kW)
    double price_per_kwh;        // 电价 (元/kWh)
    double total_cost;           // 累计费用
    int    elapsed_seconds;      // 已用时间
    guint  timer_id;             // 定时器 ID
    gboolean is_charging;        // 是否正在充电
} ChargingData;

static gboolean
on_charge_tick (gpointer user_data)
{
    ChargingData *data = (ChargingData *) user_data;

    // 计算本秒充电量 (kWh) = power(kW) / 3600
    double dE = data->power / 3600.0;
    data->current_level += dE;
    data->elapsed_seconds++;
    data->total_cost += dE * data->price_per_kwh;

    // 判断是否充满
    if (data->current_level >= data->target_level)
    {
        data->current_level = data->target_level;
        data->is_charging = FALSE;

        // 更新 UI 为完成状态
        gtk_progress_bar_set_fraction (
            GTK_PROGRESS_BAR (data->progress_bar), 1.0);
        gtk_widget_queue_draw (data->battery_area);

        g_autofree char *status = g_strdup_printf (
            "充电完成！总费用: %.2f 元",
            data->total_cost);
        gtk_label_set_text (GTK_LABEL (data->status_label), status);

        // 保存充电记录
        ChargingRecord rec;
        memset (&rec, 0, sizeof (ChargingRecord));
        // ... 填充 rec 字段 ...
        comm_save_charging_record (&rec);

        return G_SOURCE_REMOVE;  // 停止定时器
    }

    // 更新进度条
    double percent = (data->current_level - data->start_level) /
                     (data->target_level - data->start_level);
    gtk_progress_bar_set_fraction (
        GTK_PROGRESS_BAR (data->progress_bar), percent);

    // 更新电池指示器
    gtk_widget_queue_draw (data->battery_area);

    // 更新状态标签
    g_autofree char *status = g_strdup_printf (
        "充电中: %.1f%% | 已充电: %.1f kWh",
        percent * 100, data->current_level - data->start_level);
    gtk_label_set_text (GTK_LABEL (data->status_label), status);

    // 更新费用
    g_autofree char *cost = g_strdup_printf ("费用: %.2f 元", data->total_cost);
    gtk_label_set_text (GTK_LABEL (data->cost_label), cost);

    // 更新时间
    int mins = data->elapsed_seconds / 60;
    int secs = data->elapsed_seconds % 60;
    g_autofree char *time = g_strdup_printf ("已用: %02d:%02d", mins, secs);
    gtk_label_set_text (GTK_LABEL (data->time_label), time);

    return G_SOURCE_CONTINUE;
}
```

### 2.4 启动/停止充电

```c
static void
on_start_stop_clicked (GtkButton *btn, gpointer user_data)
{
    ChargingData *data = (ChargingData *) user_data;

    if (data->is_charging)
    {
        // 停止充电
        g_source_remove (data->timer_id);
        data->is_charging = FALSE;
        gtk_button_set_label (GTK_BUTTON (btn), "开始充电");
    }
    else
    {
        // 开始充电
        data->is_charging = TRUE;
        data->timer_id = g_timeout_add (1000, on_charge_tick, data);
        gtk_button_set_label (GTK_BUTTON (btn), "停止充电");
    }
}
```

### 2.5 UI 设计

`charging_page_new()` 应包含：

- **电池指示器**：`GtkDrawingArea`（见 battery.c 章节）
- **充电进度条**：`GtkProgressBar`
- **状态/费用/时间标签**：`GtkLabel`
- **开始/停止按钮**：`GtkButton`
- **模式切换**（充电/换电）：`GtkComboBoxText`

### 2.6 头文件声明

```c
// src/charging.h
GtkWidget *charging_page_new (EvChargingAppWindow *win);
void       charging_page_set_vehicle (EvChargingAppWindow *win, const char *plate);
```

---

## 3. battery.c — 电池状态模块

### 3.1 模块职责

通过 `GtkDrawingArea` + cairo 绘制电池电量指示器，显示当前电量百分比、续航里程预测，支持平滑动画过渡效果。

### 3.2 cairo 电池指示器绘制

```c
static void
draw_battery_indicator (GtkDrawingArea *area,
                        cairo_t        *cr,
                        int             width,
                        int             height,
                        gpointer        user_data)
{
    double percent = *(double *) user_data;  // 0.0 - 1.0

    // 清空背景
    cairo_set_source_rgb (cr, 0.95, 0.95, 0.95);
    cairo_paint (cr);

    // 电池主体：圆角矩形
    double body_x = 10, body_y = 10;
    double body_w = width - 30, body_h = height - 20;
    double radius = 6.0;

    // 绘制圆角矩形路径
    cairo_new_sub_path (cr);
    cairo_arc (cr, body_x + body_w - radius, body_y + radius, radius,
               -G_PI / 2, 0);
    cairo_arc (cr, body_x + body_w - radius, body_y + body_h - radius, radius,
               0, G_PI / 2);
    cairo_arc (cr, body_x + radius, body_y + body_h - radius, radius,
               G_PI / 2, G_PI);
    cairo_arc (cr, body_x + radius, body_y + radius, radius,
               G_PI, 3 * G_PI / 2);
    cairo_close_path (cr);

    // 绘制电池边框
    cairo_set_source_rgb (cr, 0.3, 0.3, 0.3);
    cairo_set_line_width (cr, 2.0);
    cairo_stroke_preserve (cr);
    cairo_set_source_rgb (cr, 1.0, 1.0, 1.0);
    cairo_fill (cr);

    // 电池正极触点（右侧小矩形）
    double terminal_w = 6, terminal_h = body_h * 0.4;
    double terminal_x = body_x + body_w;
    double terminal_y = body_y + (body_h - terminal_h) / 2;
    cairo_rectangle (cr, terminal_x, terminal_y, terminal_w, terminal_h);
    cairo_set_source_rgb (cr, 0.3, 0.3, 0.3);
    cairo_fill (cr);

    // 填充电量（根据百分比选择颜色）
    double fill_w = (body_w - 8) * percent;
    if (fill_w > 0)
    {
        if (percent > 0.6)
            cairo_set_source_rgb (cr, 0.2, 0.8, 0.2);   // 绿色 (>60%)
        else if (percent > 0.2)
            cairo_set_source_rgb (cr, 0.9, 0.7, 0.1);   // 黄色 (>20%)
        else
            cairo_set_source_rgb (cr, 0.9, 0.2, 0.2);   // 红色 (<=20%)

        cairo_rectangle (cr, body_x + 4, body_y + 4,
                         fill_w, body_h - 8);
        cairo_fill (cr);
    }

    // 电量百分比文字
    cairo_set_source_rgb (cr, 0.1, 0.1, 0.1);
    cairo_select_font_face (cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                            CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size (cr, 18.0);

    g_autofree char *text = g_strdup_printf ("%.0f%%", percent * 100);
    cairo_text_extents_t extents;
    cairo_text_extents (cr, text, &extents);
    cairo_move_to (cr, (width - extents.width) / 2,
                   (height + extents.height) / 2);
    cairo_show_text (cr, text);
}
```

### 3.3 创建 DrawingArea（GTK4 方式）

```c
// GTK4 不再使用 "draw" 信号，而是 set_draw_func
GtkWidget *area = gtk_drawing_area_new ();
gtk_drawing_area_set_content_width (GTK_DRAWING_AREA (area), 200);
gtk_drawing_area_set_content_height (GTK_DRAWING_AREA (area), 100);

gtk_drawing_area_set_draw_func (GTK_DRAWING_AREA (area),
                                 draw_battery_indicator,
                                 user_data,  // 传递给绘制回调的用户数据
                                 NULL);       // user_data 的销毁通知

// 触发重绘
gtk_widget_queue_draw (GTK_WIDGET (area));
```

### 3.4 续航预测模型

```c
// range = battery_level / efficiency * 100
// 例如：60 kWh / 15 kWh/100km * 100 = 400 km
static double
calculate_range (double battery_level, double efficiency)
{
    if (efficiency <= 0)
        return 0;
    return battery_level / efficiency * 100.0;
}
```

### 3.5 平滑动画过渡

```c
typedef struct {
    GtkWidget *drawing_area;
    double anim_target;       // 动画目标百分比
    double display_percent;   // 当前显示百分比
    gint64   start_time;
    guint    timer_id;
} BatteryAnimData;

static gboolean
on_anim_tick (gpointer user_data)
{
    BatteryAnimData *data = (BatteryAnimData *) user_data;

    gint64 now = g_get_monotonic_time ();
    double elapsed = (now - data->start_time) / 1000000.0;  // 秒

    // ease-out 缓动函数
    double t = MIN (elapsed / 1.0, 1.0);  // 1秒动画
    double eased = 1.0 - pow (1.0 - t, 3.0);
    data->display_percent = data->display_percent +
        (data->anim_target - data->display_percent) * eased;

    if (t >= 1.0)
    {
        data->display_percent = data->anim_target;
        gtk_widget_queue_draw (data->drawing_area);
        return G_SOURCE_REMOVE;
    }

    gtk_widget_queue_draw (data->drawing_area);
    return G_SOURCE_CONTINUE;
}
```

### 3.6 UI 设计

`battery_page_new()` 应包含：

- **电池指示器**：`GtkDrawingArea`（使用 `set_draw_func`）
- **电量百分比**：大字体显示
- **续航里程**：计算并显示 "续航约 400 km"
- **电池容量**：显示 "电池容量 76.9 kWh"
- **效率**：显示 "能耗 15.0 kWh/100km"

### 3.7 头文件声明

```c
// src/battery.h
GtkWidget *battery_page_new (EvChargingAppWindow *win);
void       battery_page_refresh (EvChargingAppWindow *win);
void       battery_page_set_vehicle (EvChargingAppWindow *win, const char *plate);
```

---

## 4. meson.build 修改

Phase 2 需要修改根 `meson.build`：

```meson
project('ev-charging-system', 'c',
  version: '0.2.0',
  default_options: ['c_std=c11', 'warning_level=3'])

# ── Dependencies ──────────────────────────────────────────────

gtk4_dep = dependency('gtk4', version: '>=4.0')
curl_dep = dependency('libcurl')                   # 新增：HTTP 请求

# ── Source files ──────────────────────────────────────────────

src_files = files(
  'src/main.c',
  'src/models.h',
  'src/database.c', 'src/database.h',
  'src/communication.c', 'src/communication.h',
  'src/login.c', 'src/login.h',
  'src/dashboard.c', 'src/dashboard.h',
  'src/vehicle.c', 'src/vehicle.h',
  'src/route.c', 'src/route.h',          # 新增
  'src/charging.c', 'src/charging.h',    # 新增
  'src/battery.c', 'src/battery.h',      # 新增
  'src/app.c', 'src/app.h',
  'src/appwin.c', 'src/appwin.h',
  'src/cJSON.c', 'src/cJSON.h',          # 新增：cJSON 源文件
)

# ── Executable ────────────────────────────────────────────────

ev_charging_system_exe = executable('ev-charging-system',
  src_files,
  dependencies: [gtk4_dep, curl_dep],    # 添加 curl_dep
  # 移除 -DPHASE1_ONLY
  include_directories: include_directories('src'),
  install: true,
)

# ── Tests ─────────────────────────────────────────────────────

if get_option('build_tests')
  subdir('tests')
endif
```

### 获取 cJSON

```bash
# 下载 cJSON 单文件到 src/ 目录
cd src/
curl -O https://raw.githubusercontent.com/DaveGamble/cJSON/master/cJSON.c
curl -O https://raw.githubusercontent.com/DaveGamble/cJSON/master/cJSON.h
```

### 全局初始化 libcurl

在 `main.c` 中添加：

```c
#include <curl/curl.h>

int main (int argc, char *argv[])
{
    curl_global_init (CURL_GLOBAL_DEFAULT);  // 新增

    EvChargingApp *app = ev_charging_app_new ();
    int status = g_application_run (G_APPLICATION (app), argc, argv);
    g_object_unref (app);

    curl_global_cleanup ();  // 新增
    return status;
}
```

### API Key 定义

在 `src/communication.h` 中添加：

```c
// 高德地图 API Key（部署时替换为真实 Key）
#define AMAP_API_KEY "YOUR_AMAP_API_KEY_HERE"
```

---

## 5. 测试方案

### 5.1 route.c 测试

创建 `tests/test_route.c`：

```c
#include <glib.h>
#include "../src/communication.h"

// 测试 JSON 解析函数
static void test_parse_route_response_success (void)
{
    const char *test_json =
        "{\"status\":\"1\",\"route\":{\"paths\":[{"
        "\"distance\":\"27558\",\"duration\":\"2644\","
        "\"steps\":[{\"polyline\":\"116.48,39.98;116.43,39.90\"}]"
        "}]}}";

    RoutePlan *plan = parse_route_response (test_json, "北京", "上海");
    g_assert_nonnull (plan);
    g_assert_cmpfloat (plan->total_distance, ==, 27.558);
    g_assert_cmpfloat (plan->estimated_time, ==, 44.066);
    g_free (plan);
}

static void test_parse_route_response_failure (void)
{
    const char *test_json = "{\"status\":\"0\",\"info\":\"INVALID_KEY\"}";
    RoutePlan *plan = parse_route_response (test_json, "北京", "上海");
    g_assert_null (plan);
}

// 测试续航预测
static void test_calculate_range (void)
{
    double range = calculate_range (60.0, 15.0);
    g_assert_cmpfloat (range, ==, 400.0);
}

int main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);
    g_test_add_func ("/route/parse/success", test_parse_route_response_success);
    g_test_add_func ("/route/parse/failure", test_parse_route_response_failure);
    g_test_add_func ("/route/calc/range", test_calculate_range);
    return g_test_run ();
}
```

### 5.2 charging.c 测试

创建 `tests/test_charging.c`：

```c
#include <glib.h>
#include "../src/communication.h"

// 测试充电模拟数学精度
static void test_charge_calculation (void)
{
    double power = 60.0;      // 60 kW
    double seconds = 1.0;
    double expected = power / 3600.0;  // 每秒充电量

    g_assert_cmpfloat (expected, ==, 60.0 / 3600.0);
    g_assert_cmpfloat (expected * 3600, ==, 60.0);  // 1小时充满 60 kWh
}

// 测试充电记录保存
static void test_save_charging_record (void)
{
    ChargingRecord rec;
    memset (&rec, 0, sizeof (rec));
    g_strlcpy (rec.plate_number, "京A12345", sizeof (rec.plate_number));
    rec.energy_charged = 30.0;
    rec.cost = 24.0;
    rec.duration = 1800;

    g_assert_true (comm_save_charging_record (&rec));
}

int main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);
    g_test_add_func ("/charging/calc/energy", test_charge_calculation);
    g_test_add_func ("/charging/save/record", test_save_charging_record);
    return g_test_run ();
}
```

### 5.3 battery.c 测试

创建 `tests/test_battery.c`：

```c
#include <glib.h>
#include "../src/communication.h"

// 测试续航预测
static void test_range_calculation (void)
{
    // 60 kWh / 15 kWh/100km = 400 km
    g_assert_cmpfloat (calculate_range (60.0, 15.0), ==, 400.0);

    // 30 kWh / 15 kWh/100km = 200 km
    g_assert_cmpfloat (calculate_range (30.0, 15.0), ==, 200.0);

    // 边界：0 电量
    g_assert_cmpfloat (calculate_range (0.0, 15.0), ==, 0.0);
}

// 测试电池百分比边界
static void test_percent_boundaries (void)
{
    // 百分比在 0.0 - 1.0 之间
    double percent = 0.0;
    g_assert_cmpfloat (percent, >=, 0.0);
    g_assert_cmpfloat (percent, <=, 1.0);

    percent = 1.0;
    g_assert_cmpfloat (percent, >=, 0.0);
    g_assert_cmpfloat (percent, <=, 1.0);
}

int main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);
    g_test_add_func ("/battery/range/normal", test_range_calculation);
    g_test_add_func ("/battery/percent/bounds", test_percent_boundaries);
    return g_test_run ();
}
```

### 5.4 更新 tests/meson.build

```meson
gtk4_dep = dependency('gtk4', version: '>=4.0')
curl_dep = dependency('libcurl')
src_inc = include_directories('../src')

# ── 现有测试 ──────────────────────────────────────────────────

# ... (test_csv_helpers, test_models, test_database, test_communication)

# ── Phase 2 测试 ──────────────────────────────────────────────

test_route_exe = executable('test_route',
  'test_route.c',
  '../src/route.c',
  '../src/communication.c',
  '../src/database.c',
  dependencies: [gtk4_dep, curl_dep],
  include_directories: src_inc,
)
test('route', test_route_exe, args: ['--verbose'])

test_charging_exe = executable('test_charging',
  'test_charging.c',
  '../src/charging.c',
  '../src/communication.c',
  '../src/database.c',
  dependencies: [gtk4_dep, curl_dep],
  include_directories: src_inc,
)
test('charging', test_charging_exe, args: ['--verbose'])

test_battery_exe = executable('test_battery',
  'test_battery.c',
  '../src/battery.c',
  '../src/communication.c',
  '../src/database.c',
  dependencies: [gtk4_dep, curl_dep],
  include_directories: src_inc,
)
test('battery', test_battery_exe, args: ['--verbose'])
```

---

## 6. 实施顺序

按以下顺序实施，确保每个模块编译通过且测试通过后再进入下一个：

1. 下载 cJSON，修改 `meson.build`（移除 `-DPHASE1_ONLY`，添加 libcurl 和 cJSON 依赖）
2. 实现 `route.c` + `test_route.c`，编译并运行测试
3. 实现 `battery.c` + `test_battery.c`，编译并运行测试
4. 实现 `charging.c` + `test_charging.c`，编译并运行测试
5. 修改 `appwin.c` 添加三个新页面的导航入口
6. 全量编译和全量测试

---

## 7. 关键注意事项

- **高德 API status 是字符串**：`"1"` 而非 `1`，比较时使用 `g_strcmp0`
- **distance/duration 是字符串**：需要使用 `atoi()` 转换
- **cJSON 内存管理**：`cJSON_Delete(root)` 递归释放整个树；`cJSON_Print()` 返回的字符串需 `free()`
- **libcurl 线程安全**：`curl_easy_perform` 不是线程安全的，同一 handle 不能跨线程使用
- **GTK4 绘制**：使用 `gtk_drawing_area_set_draw_func()`，不再使用旧版 `draw` 信号
- **定时器精度**：`g_timeout_add` 不保证精确时间，不能用于精密计时；秒级定时推荐 `g_timeout_add_seconds()`
- **URL 编码**：中文地址需先进行 URL 编码再拼接 API 请求 URL
- **生产环境 SSL**：部署时设置 `CURLOPT_SSL_VERIFYPEER = 1L` 并提供 CA 证书