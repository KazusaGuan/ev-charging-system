# 新能源汽车自动充电系统 — Code Wiki

> **项目名称**: 新能源汽车自动充电系统模拟系统 (EV Charging System)  
> **技术栈**: C / GTK4 / GLib / GIO / CSV / MySQL / Meson+Ninja  
> **应用 ID**: `org.evcharging.app`  
> **文档版本**: 1.0  
> **最后更新**: 2025-07-06

---

## 目录

1. [项目整体架构](#1-项目整体架构)
2. [模块划分与职责](#2-模块划分与职责)
3. [关键数据结构与类](#3-关键数据结构与类)
4. [函数详细说明](#4-函数详细说明)
5. [模块依赖关系](#5-模块依赖关系)
6. [数据流与交互流程](#6-数据流与交互流程)
7. [项目运行方式](#7-项目运行方式)
8. [界面设计与导航](#8-界面设计与导航)

---

## 1. 项目整体架构

### 1.1 架构概览

本项目采用 **C/S 架构 + GTK4 前端框架**，遵循 GObject 类型系统规范，整体为 **分层架构** 设计：

```
┌──────────────────────────────────────────────────────────────────┐
│                         main.c                                   │
│                      (程序入口点)                                   │
└────────────────────────┬─────────────────────────────────────────┘
                         │ 创建并运行
                         ▼
┌──────────────────────────────────────────────────────────────────┐
│                      app.c / app.h                                │
│               EvChargingApp (GtkApplication)                      │
│                 负责应用生命周期管理                                 │
└────────────────────────┬─────────────────────────────────────────┘
                         │ activate → 创建主窗口
                         ▼
┌──────────────────────────────────────────────────────────────────┐
│                    appwin.c / appwin.h                            │
│            EvChargingAppWindow (GtkApplicationWindow)             │
│                      主窗口 - 布局中枢                              │
│                                                                   │
│  ┌─────────────────────────────────────────────────────────────┐ │
│  │                     GtkStack (页面容器)                       │ │
│  │                                                              │ │
│  │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌───────────────┐  │ │
│  │  │ 登录/注册 │ │ 主界面   │ │ 车辆管理 │ │ 路径规划      │  │ │
│  │  │ login.c  │ │ dashboard│ │ vehicle.c│ │ route.c       │  │ │
│  │  └──────────┘ └──────────┘ └──────────┘ └───────────────┘  │ │
│  │                                                              │ │
│  │  ┌──────────┐ ┌──────────┐                                  │ │
│  │  │ 充电模拟 │ │ 电池状态 │                                  │ │
│  │  │charging.c│ │ battery.c│                                  │ │
│  │  └──────────┘ └──────────┘                                  │ │
│  └─────────────────────────────────────────────────────────────┘ │
└───────────────┬──────────────────────────────────────────────────┘
                │
                │ 数据请求
                ▼
┌──────────────────────────────────────────────────────────────────┐
│                  communication.c / communication.h                │
│                      通信模拟层 (C/S 桥接)                          │
│        模拟客户端与服务端通信，直接对接数据库层                         │
└───────────────┬──────────────────────────────────────────────────┘
                │
                ▼
┌──────────────────────────────────────────────────────────────────┐
│                    database.c / database.h                        │
│                        数据持久层                                   │
│              CSV 文件读写 / MySQL 数据库操作                         │
│                                                                   │
│  ┌────────────┐ ┌────────────┐ ┌──────────────┐ ┌────────────┐  │
│  │ users.csv  │ │vehicles.csv│ │ stations.csv │ │records.csv │  │
│  │ 用户数据    │ │ 车辆数据    │ │ 充电桩数据    │ │ 充电记录    │  │
│  └────────────┘ └────────────┘ └──────────────┘ └────────────┘  │
└──────────────────────────────────────────────────────────────────┘
```

### 1.2 架构分层说明

| 层级 | 模块 | 职责 |
|------|------|------|
| **表示层** | `login.c`, `dashboard.c`, `vehicle.c`, `route.c`, `charging.c`, `battery.c` | 各功能界面的 UI 构建与用户交互 |
| **窗口层** | `appwin.c` | 全局布局管理、页面切换 (GtkStack)、状态持有 |
| **应用层** | `app.c` | 应用生命周期、GTK 主循环管理 |
| **通信层** | `communication.c` | 模拟 C/S 通信，封装数据请求/响应语义 |
| **数据层** | `database.c` | CSV/MySQL 数据读写、查询、持久化 |

### 1.3 源文件清单

| 文件 | 类型 | 说明 |
|------|------|------|
| `main.c` | 入口 | 创建 `EvChargingApp` 并启动 GTK 主循环 |
| `app.c` / `app.h` | 应用类 | 继承 `GtkApplication`，管理应用激活 |
| `appwin.c` / `appwin.h` | 窗口类 | 继承 `GtkApplicationWindow`，GtkStack 页面容器 |
| `models.h` | 数据模型 | 核心数据结构定义（User, Vehicle, Station, Record 等） |
| `login.c` / `login.h` | 界面模块 | 登录、注册、找回密码界面 |
| `dashboard.c` / `dashboard.h` | 界面模块 | 主界面仪表盘，各功能入口 |
| `vehicle.c` / `vehicle.h` | 界面模块 | 车辆信息管理、绑定/解绑、车辆详情 |
| `route.c` / `route.h` | 界面模块 | 路径规划、高德地图 API 调用、充电桩展示 |
| `charging.c` / `charging.h` | 界面模块 | 充电/换电过程模拟、进度可视化 |
| `battery.c` / `battery.h` | 界面模块 | 电池状态显示、剩余里程预测 |
| `communication.c` / `communication.h` | 通信层 | 模拟客户端-服务端通信，封装数据请求 |
| `database.c` / `database.h` | 数据层 | CSV/MySQL 数据读写操作 |
| `meson.build` | 构建 | Meson 构建定义文件 |

### 1.4 GObject 类型继承关系

```
GObject
  └── GApplication
        └── GtkApplication
              └── EvChargingApp          (app.c / app.h)

GObject
  └── GtkWidget
        └── GtkWindow
              └── GtkApplicationWindow
                    └── EvChargingAppWindow  (appwin.c / appwin.h)
```

---

## 2. 模块划分与职责

### 2.1 模块总览

```
                        ┌───────────────┐
                        │    main.c     │
                        │   入口模块     │
                        └───────┬───────┘
                                │
                        ┌───────▼───────┐
                        │  app.c / .h   │
                        │  应用模块      │
                        └───────┬───────┘
                                │
                        ┌───────▼───────┐
                        │ appwin.c / .h │
                        │  窗口模块      │
                        └───┬───┬───┬───┘
                            │   │   │
        ┌───────────────────┼───┼───┼───────────────────┐
        │                   │   │   │                   │
        ▼                   ▼   │   ▼                   ▼
┌──────────────┐  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐
│  login.c/.h  │  │vehicle.c/.h  │  │  route.c/.h  │  │charging.c/.h │
│  登录/注册    │  │  车辆管理     │  │  路径规划     │  │  充电模拟     │
└──────┬───────┘  └──────┬───────┘  └──────┬───────┘  └──────┬───────┘
       │                 │                 │                 │
       └─────────┬───────┴────────┬────────┴─────────────────┘
                 │                │
                 ▼                ▼
       ┌──────────────┐  ┌──────────────┐
       │dashboard.c/.h│  │ battery.c/.h │
       │   主界面      │  │  电池状态     │
       └──────┬───────┘  └──────┬───────┘
              │                 │
              └────────┬────────┘
                       │
                       ▼
              ┌──────────────────┐
              │communication.c/.h│
              │   通信模拟层       │
              └────────┬─────────┘
                       │
                       ▼
              ┌──────────────────┐
              │  database.c/.h   │
              │   数据持久层       │
              └──────────────────┘
```

### 2.2 各模块职责

#### 2.2.1 入口模块 (`main.c`)

- **职责**: 程序启动入口，创建 `EvChargingApp` 实例并运行 GTK 事件循环
- **代码量**: 极简（约 5 行），仅负责创建和运行
- **对外接口**: 无

```
main() → ev_charging_app_new() → g_application_run()
```

#### 2.2.2 应用模块 (`app.c` / `app.h`)

- **职责**: 封装 `GtkApplication`，处理应用级别生命周期
- **关键行为**:
  - 在 `activate` 信号中创建主窗口并显示
  - 设置应用唯一 ID (`org.evcharging.app`)
  - 初始化数据库连接（调用 `database_init()`）
  - 设置 `G_APPLICATION_DEFAULT_FLAGS` 标志

#### 2.2.3 窗口模块 (`appwin.c` / `appwin.h`)

- **职责**: 主窗口 UI 构建与全局状态管理，充当各子模块的**调度中枢**
- **持有资源**:
  - `GtkStack` — 页面容器，管理所有界面切换
  - 当前登录用户信息 (`current_user`)
  - 当前激活车辆信息 (`current_vehicle`)
  - 顶部导航栏/侧边栏控件
- **对外暴露的访问器**:
  - `get_stack()` — 获取页面栈，供各模块切换页面
  - `get/set_current_user()` — 当前登录用户的读写
  - `get/set_current_vehicle()` — 当前选中车辆的读写
  - `switch_page(name)` — 切换到指定页面
  - `show_message(msg)` — 显示全局提示消息

#### 2.2.4 登录/注册模块 (`login.c` / `login.h`)

- **职责**: 用户身份认证，包括登录、注册、密码找回三个子界面
- **核心功能**:
  - 手机号 + 密码登录
  - 新用户注册（手机号 + 验证码模拟 + 两次密码确认）
  - 密码找回流程
  - 登录成功 → 切换到主界面
  - 输入校验（手机号格式、密码长度、验证码匹配）

#### 2.2.5 仪表盘模块 (`dashboard.c` / `dashboard.h`)

- **职责**: 登录后的主界面，展示各功能入口和概要信息
- **核心功能**:
  - 显示当前车辆概要（电量、续航）
  - 各功能模块入口按钮（车辆管理、路径规划、充电模拟、电池状态）
  - 最近充电记录摘要
  - 快捷操作入口

#### 2.2.6 车辆管理模块 (`vehicle.c` / `vehicle.h`)

- **职责**: 用户车辆信息管理
- **核心功能**:
  - 显示已绑定车辆列表（车牌号、车型）
  - 通过车牌号添加/绑定车辆
  - 解绑车辆
  - 设置当前使用车辆
  - 查询车辆详细信息（VIN码、车型、电池容量等）

#### 2.2.7 路径规划模块 (`route.c` / `route.h`)

- **职责**: 行程路径规划与沿途充电桩展示
- **核心功能**:
  - 显示地图和当前位置
  - 选择起点/输入终点
  - 调用高德地图 API 进行路径规划
  - 判断是否需要中途充电
  - 显示沿途充电桩/换电站位置
  - 计算预计里程和所需电量

#### 2.2.8 充电模拟模块 (`charging.c` / `charging.h`)

- **职责**: 充电/换电过程的可视化模拟
- **核心功能**:
  - 充电/换电模式选择
  - 充电进度条实时显示
  - 电量变化动画
  - 充满自动停止
  - 费用计算与显示
  - 充电过程记录保存

#### 2.2.9 电池状态模块 (`battery.c` / `battery.h`)

- **职责**: 电池状态查询与续航预测
- **核心功能**:
  - 获取当前车辆电池状态
  - 显示电池电量百分比、电压、温度
  - 基于电量-里程数学模型预测剩余续航
  - 历史行驶里程查询
  - 能耗统计图表

#### 2.2.10 通信模拟层 (`communication.c` / `communication.h`)

- **职责**: 模拟客户端与服务端之间的数据通信（替代 Socket）
- **核心功能**:
  - 封装所有数据请求函数（`comm_request_*` 系列）
  - 模拟异步请求/响应语义
  - 提供统一的数据获取接口给上层模块
  - 隔离表示层与数据层

#### 2.2.11 数据持久层 (`database.c` / `database.h`)

- **职责**: 数据的存储、读取、查询
- **核心功能**:
  - CSV 文件读写（用户、车辆、充电桩、充电记录）
  - MySQL 数据库连接与操作（扩展模式）
  - CRUD 操作封装（`db_user_*`, `db_vehicle_*`, `db_station_*`, `db_record_*`）
  - 数据格式转换

---

## 3. 关键数据结构与类

### 3.1 EvChargingApp

**定义位置**: `app.h`

```c
#define EV_CHARGING_APP_TYPE (ev_charging_app_get_type ())
G_DECLARE_FINAL_TYPE (EvChargingApp, ev_charging_app, EV_CHARGING, APP, GtkApplication)
```

| 项目 | 值 |
|------|-----|
| 父类 | `GtkApplication` |
| 类型宏 | `EV_CHARGING_APP_TYPE` |
| 实例结构 | `struct _EvChargingApp { GtkApplication parent; }` |
| 应用 ID | `org.evcharging.app` |
| 类型声明 | `G_DECLARE_FINAL_TYPE`（不可继承） |

### 3.2 EvChargingAppWindow

**定义位置**: `appwin.h`

```c
G_DECLARE_FINAL_TYPE (EvChargingAppWindow, ev_charging_app_window,
                      EV_CHARGING, APP_WINDOW, GtkApplicationWindow)
```

**实例结构** (`appwin.c`):

| 字段 | 类型 | 说明 |
|------|------|------|
| `parent` | `GtkApplicationWindow` | 父类实例 |
| `stack` | `GtkWidget *` | GtkStack 页面容器，管理所有界面切换 |
| `header_bar` | `GtkWidget *` | 顶部标题栏 |
| `nav_sidebar` | `GtkWidget *` | 侧边栏导航（主界面可见） |
| `current_user` | `User *` | 当前登录用户信息 |
| `current_vehicle` | `Vehicle *` | 当前选中的车辆 |

### 3.3 核心数据模型 (`models.h`)

```c
/* ── 用户模型 ───────────────────────────────────────────────── */
typedef struct {
    char    phone[12];       // 手机号 (11位)
    char    password[65];    // 密码哈希 (SHA-256)
    char    username[64];    // 用户名
    char    id_number[19];   // 身份证号
    time_t  created_at;      // 注册时间
    int     vehicle_count;   // 绑定车辆数
} User;

/* ── 车辆模型 ───────────────────────────────────────────────── */
typedef struct {
    char    vin[18];          // 车辆识别码 (VIN)
    char    plate_number[16]; // 车牌号
    char    brand[32];        // 品牌
    char    model[64];        // 车型
    double  battery_capacity; // 电池容量 (kWh)
    double  battery_level;    // 当前电量 (kWh)
    double  battery_percent;  // 电量百分比 (0-100)
    double  odometer;         // 总里程 (km)
    double  efficiency;       // 能耗效率 (kWh/100km)
    char    owner_phone[12];  // 所属用户手机号
} Vehicle;

/* ── 充电桩模型 ─────────────────────────────────────────────── */
typedef struct {
    char    station_id[32];   // 充电桩ID
    char    name[64];         // 充电站名称
    double  longitude;        // 经度
    double  latitude;         // 纬度
    char    address[256];     // 地址
    double  power;            // 功率 (kW)
    int     total_ports;      // 总端口数
    int     available_ports;  // 可用端口数
    int     type;             // 0=充电桩, 1=换电站
} ChargingStation;

/* ── 充电记录模型 ───────────────────────────────────────────── */
typedef struct {
    int     record_id;        // 记录ID
    char    plate_number[16]; // 车牌号
    char    station_id[32];   // 充电桩ID
    time_t  start_time;       // 开始时间
    time_t  end_time;         // 结束时间
    double  energy_charged;   // 充电量 (kWh)
    double  cost;             // 费用 (元)
    double  start_level;      // 起始电量 (kWh)
    double  end_level;        // 结束电量 (kWh)
    int     type;             // 0=充电, 1=换电
} ChargingRecord;

/* ── 路径规划模型 ────────────────────────────────────────────── */
typedef struct {
    char    origin[256];      // 起点
    char    destination[256]; // 终点
    double  total_distance;   // 总距离 (km)
    double  estimated_time;   // 预计时间 (min)
    double  energy_required;  // 所需电量 (kWh)
    int     need_charge;      // 是否需要中途充电
    GPtrArray *stations;      // 沿途充电桩列表 (ChargingStation*)
} RoutePlan;
```

### 3.4 数据存储文件

| 文件 | 字段 | 说明 |
|------|------|------|
| `users.csv` | phone, password_hash, username, id_number, created_at, vehicle_count | 用户账户数据 |
| `vehicles.csv` | vin, plate_number, brand, model, battery_capacity, battery_level, battery_percent, odometer, efficiency, owner_phone | 车辆信息数据 |
| `stations.csv` | station_id, name, longitude, latitude, address, power, total_ports, available_ports, type | 充电桩/换电站数据 |
| `records.csv` | record_id, plate_number, station_id, start_time, end_time, energy_charged, cost, start_level, end_level, type | 充电/换电记录 |

---

## 4. 函数详细说明

### 4.1 入口模块 (`main.c`)

#### `main(int argc, char *argv[])`

```
返回值: int (退出码)
参数:
  argc  — 命令行参数个数
  argv  — 命令行参数数组
```

- 调用 `ev_charging_app_new()` 创建应用实例
- 调用 `g_application_run()` 进入 GTK 主循环

---

### 4.2 应用模块 (`app.c`)

#### `ev_charging_app_new(void)`

```
返回值: EvChargingApp * (新创建的应用实例)
```

- 使用 `g_object_new()` 创建实例
- 设置 `application-id` = `"org.evcharging.app"`
- 设置 `flags` = `G_APPLICATION_DEFAULT_FLAGS`

#### `ev_charging_app_activate(GApplication *app)` — activate 回调

```
参数: app — 被激活的应用
```

- 调用 `database_init()` 初始化数据库连接
- 创建 `EvChargingAppWindow` 实例
- 调用 `gtk_window_present()` 显示窗口

---

### 4.3 窗口模块 (`appwin.c`)

#### 构造函数

##### `ev_charging_app_window_new(EvChargingApp *app)`

```
返回值: EvChargingAppWindow *
参数: app — 关联的 EvChargingApp 实例
```

#### 公共访问器

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `get_stack()` | `GtkWidget *` | 获取 GtkStack 页面容器 |
| `get_current_user()` | `User *` | 获取当前登录用户 |
| `set_current_user(User *)` | `void` | 设置当前登录用户 |
| `get_current_vehicle()` | `Vehicle *` | 获取当前选中车辆 |
| `set_current_vehicle(Vehicle *)` | `void` | 设置当前选中车辆 |
| `switch_page(const char *name)` | `void` | 切换到指定页面 |
| `show_message(const char *msg)` | `void` | 在状态栏显示提示消息 |

#### 窗口初始化

##### `ev_charging_app_window_init(EvChargingAppWindow *win)` — GObject init

UI 构建顺序:
1. 设置窗口标题"新能源汽车自动充电系统"，默认大小 1024×768
2. 创建 GtkHeaderBar 标题栏
3. 创建 GtkStack 作为页面容器
4. 向 Stack 中添加所有功能页面（login, dashboard, vehicle, route, charging, battery）
5. 加载 CSS 样式
6. 默认显示登录页面
7. 连接窗口关闭信号

---

### 4.4 登录/注册模块 (`login.c`)

#### `login_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (登录页面根控件)
参数: win — 主窗口
```

- 构建登录界面：手机号输入框、密码输入框、登录按钮、注册/找回密码链接
- 登录按钮点击时验证凭据，调用 `comm_user_login()`
- 登录成功后调用 `switch_page("dashboard")` 跳转主界面

#### `register_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (注册页面根控件)
```

- 构建注册界面：手机号、验证码、两次密码输入、注册按钮
- 验证码使用随机数模拟发送
- 两次密码一致性校验
- 注册成功后自动登录并跳转

#### `password_recovery_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (找回密码页面根控件)
```

- 手机号验证 → 验证码确认 → 设置新密码
- 流程与注册类似，但仅更新密码字段

#### 内部辅助函数

| 函数 | 说明 |
|------|------|
| `validate_phone(const char *)` | 校验手机号格式（11位数字） |
| `validate_password(const char *)` | 校验密码强度（≥6位） |
| `generate_verification_code()` | 生成6位随机验证码 |
| `on_login_clicked(GtkButton*, gpointer)` | 登录按钮回调 |
| `on_register_clicked(GtkButton*, gpointer)` | 注册按钮回调 |

---

### 4.5 仪表盘模块 (`dashboard.c`)

#### `dashboard_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (仪表盘页面根控件)
```

- 构建主界面布局：顶部车辆概要卡片 + 中部功能入口网格 + 底部最近记录
- 功能入口按钮：
  - "我的车辆" → `switch_page("vehicle")`
  - "路径规划" → `switch_page("route")`
  - "充电模拟" → `switch_page("charging")`
  - "电池状态" → `switch_page("battery")`
- 每次页面显示时刷新概要数据

#### `dashboard_refresh(EvChargingAppWindow *win)`

```
参数: win — 主窗口
```

- 刷新仪表盘上的车辆概要信息
- 从 `communication.c` 获取最新数据
- 更新电量显示、续航预测、最近充电记录

---

### 4.6 车辆管理模块 (`vehicle.c`)

#### `vehicle_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (车辆管理页面根控件)
```

- 构建车辆管理界面：
  - 当前使用车辆信息卡片（高亮显示）
  - 已绑定车辆列表（GtkListBox）
  - "添加车辆"按钮
  - 每辆车显示：车牌号、车型、设为当前使用、解绑按钮

#### `vehicle_detail_page_new(EvChargingAppWindow *win, Vehicle *v)`

```
返回值: GtkWidget * (车辆详情页面)
参数:
  win — 主窗口
  v   — 要展示的车辆
```

- 显示车辆完整信息：VIN码、车牌、品牌、车型、电池容量、里程等
- 从服务器获取最新数据

#### 内部辅助函数

| 函数 | 说明 |
|------|------|
| `on_add_vehicle_clicked()` | 弹出添加车辆对话框（输入车牌号） |
| `on_set_current_clicked()` | 将指定车辆设为当前使用 |
| `on_unbind_clicked()` | 解绑车辆，确认后从列表中移除 |
| `build_vehicle_row(Vehicle *)` | 构建车辆列表行控件 |

---

### 4.7 路径规划模块 (`route.c`)

#### `route_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (路径规划页面根控件)
```

- 构建路径规划界面：
  - 起点输入框（默认当前位置）
  - 终点输入框
  - 规划按钮
  - 结果显示区：总距离、预计时间、所需电量
  - 沿途充电桩列表

#### `route_plan_execute(EvChargingAppWindow *win, const char *origin, const char *dest)`

```
参数:
  win    — 主窗口
  origin — 起点
  dest   — 终点
```

**执行流程**:

```
route_plan_execute(win, origin, dest)
  │
  ├─ 1. 调用高德地图 API 获取路径规划结果
  ├─ 2. 计算总距离和所需电量
  ├─ 3. 判断是否需要中途充电
  │     └─ 获取当前车辆电量，对比所需电量
  ├─ 4. 若需充电：查询沿途充电桩/换电站
  │     └─ 调用 comm_query_stations_along_route()
  ├─ 5. 更新 UI 显示结果
  └─ 6. 在地图上标注路径和充电桩位置
```

#### 内部辅助函数

| 函数 | 说明 |
|------|------|
| `call_amap_api(const char*, const char*)` | 调用高德地图路径规划 API |
| `parse_amap_response(const char*)` | 解析 API 返回的 JSON 数据 |
| `calculate_energy_required(double distance)` | 根据距离和车辆能耗计算所需电量 |
| `check_need_charge(double required, double current)` | 判断是否需要中途充电 |
| `build_station_row(ChargingStation*)` | 构建充电桩信息行 |

---

### 4.8 充电模拟模块 (`charging.c`)

#### `charging_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (充电模拟页面根控件)
```

- 构建充电模拟界面：
  - 模式选择（充电/换电）
  - 充电桩选择
  - 实时电量显示（GtkProgressBar）
  - 充电进度百分比
  - 当前功率、已充电量、预计剩余时间
  - 费用实时计算
  - 开始/停止按钮

#### `charging_simulation_start(EvChargingAppWindow *win, ChargingStation *station, int mode)`

```
参数:
  win     — 主窗口
  station — 选择的充电桩
  mode    — 0=充电, 1=换电
```

**执行流程**:

```
charging_simulation_start(win, station, mode)
  │
  ├─ 1. 获取当前车辆电池状态
  ├─ 2. 初始化模拟参数（功率、目标电量、费率）
  ├─ 3. 启动 GTK 定时器 (g_timeout_add, 每秒更新)
  │     │
  │     ├─ 计算本秒充电量
  │     ├─ 更新电池电量
  │     ├─ 更新进度条
  │     ├─ 计算累计费用
  │     └─ 判断是否充满
  │           ├─ 未满 → 继续
  │           └─ 已满 → 自动停止、保存记录
  └─ 4. 显示实时充电信息
```

#### 内部辅助函数

| 函数 | 说明 |
|------|------|
| `on_charge_tick(gpointer)` | 定时器回调，每秒更新充电状态 |
| `calculate_cost(double kwh, double rate)` | 计算充电费用 |
| `save_charging_record(ChargingRecord*)` | 保存充电记录到数据库 |
| `update_progress_display()` | 更新进度条和状态标签 |
| `on_charging_stop()` | 停止充电，保存记录 |

---

### 4.9 电池状态模块 (`battery.c`)

#### `battery_page_new(EvChargingAppWindow *win)`

```
返回值: GtkWidget * (电池状态页面根控件)
```

- 构建电池状态界面：
  - 电池电量可视化（圆形进度/电池图标）
  - 电量百分比数值
  - 电压、温度信息
  - 剩余续航预测（基于数学模型）
  - 历史行驶里程
  - 能耗统计

#### `battery_predict_range(Vehicle *v)`

```
返回值: double (预测剩余续航, km)
参数: v — 当前车辆
```

- 基于数学模型计算剩余续航：
  - `range = battery_level / efficiency * 100`
  - 考虑温度、驾驶习惯等修正因子
  - 返回保守估计值

#### 内部辅助函数

| 函数 | 说明 |
|------|------|
| `get_battery_status(Vehicle *)` | 从服务器获取最新电池状态 |
| `draw_battery_indicator(GtkDrawingArea*, cairo_t*, ...)` | 绘制电池电量指示器 |
| `calculate_range(Vehicle *)` | 续航预测核心算法 |
| `query_history_mileage(const char *plate)` | 查询历史行驶里程 |

---

### 4.10 通信模拟层 (`communication.c`)

#### 公共接口

| 函数 | 说明 |
|------|------|
| `comm_user_login(const char *phone, const char *password)` | 用户登录验证，返回 User* |
| `comm_user_register(const char *phone, const char *password, const char *username)` | 用户注册，返回成功标志 |
| `comm_user_update_password(const char *phone, const char *new_password)` | 更新密码 |
| `comm_get_vehicles(const char *phone)` | 获取用户绑定的车辆列表 |
| `comm_add_vehicle(const char *phone, const char *plate)` | 绑定车辆 |
| `comm_remove_vehicle(const char *plate)` | 解绑车辆 |
| `comm_get_vehicle_info(const char *plate)` | 获取车辆详细信息 |
| `comm_get_battery_status(const char *plate)` | 获取电池状态 |
| `comm_query_stations(const char *area)` | 查询区域内充电桩 |
| `comm_query_stations_along_route(RoutePlan *plan)` | 查询沿途充电桩 |
| `comm_plan_route(const char *origin, const char *dest)` | 路径规划请求 |
| `comm_save_charging_record(ChargingRecord *rec)` | 保存充电记录 |
| `comm_get_charging_history(const char *plate)` | 查询充电历史 |

**实现说明**: 所有 `comm_*` 函数内部直接调用 `database.c` 的对应函数，封装了"请求-响应"语义。当需要扩展为真正的 Socket 通信时，只需修改此层实现，上层界面模块无需改动。

---

### 4.11 数据持久层 (`database.c`)

#### CSV 操作函数

| 函数 | 说明 |
|------|------|
| `db_init()` | 初始化数据库，创建必要的 CSV 文件 |
| `db_read_users(const char *filename)` | 读取用户数据 CSV，返回 GPtrArray* |
| `db_write_users(const char *filename, GPtrArray *users)` | 写入用户数据 CSV |
| `db_find_user_by_phone(const char *phone)` | 按手机号查找用户 |
| `db_append_user(User *u)` | 追加新用户到 CSV |
| `db_read_vehicles(const char *filename)` | 读取车辆数据 CSV |
| `db_write_vehicles(const char *filename, GPtrArray *vehicles)` | 写入车辆数据 CSV |
| `db_find_vehicles_by_owner(const char *phone)` | 按车主查找车辆列表 |
| `db_find_vehicle_by_plate(const char *plate)` | 按车牌号查找车辆 |
| `db_read_stations(const char *filename)` | 读取充电桩数据 CSV |
| `db_find_stations_by_area(double lon, double lat, double radius)` | 按区域查询充电桩 |
| `db_read_records(const char *filename)` | 读取充电记录 CSV |
| `db_append_record(ChargingRecord *rec)` | 追加充电记录 |
| `db_find_records_by_plate(const char *plate)` | 按车牌号查询充电记录 |

#### MySQL 扩展函数

| 函数 | 说明 |
|------|------|
| `db_mysql_connect()` | 建立 MySQL 连接 |
| `db_mysql_query(const char *sql)` | 执行 SQL 查询 |
| `db_mysql_use(int use_mysql)` | 切换 CSV/MySQL 模式 |

---

## 5. 模块依赖关系

### 5.1 编译依赖图

```
main.c
  └── app.h
        └── <gtk/gtk.h>

app.c
  ├── app.h
  ├── appwin.h
  └── database.h

appwin.c
  ├── appwin.h
  │     └── app.h
  ├── models.h
  ├── login.h
  ├── dashboard.h
  ├── vehicle.h
  ├── route.h
  ├── charging.h
  └── battery.h

login.c
  ├── login.h
  ├── appwin.h
  └── communication.h

vehicle.c
  ├── vehicle.h
  ├── appwin.h
  └── communication.h

route.c
  ├── route.h
  ├── appwin.h
  ├── communication.h
  └── <json-glib/json-glib.h>   (高德 API JSON 解析)

charging.c
  ├── charging.h
  ├── appwin.h
  └── communication.h

battery.c
  ├── battery.h
  ├── appwin.h
  └── communication.h

communication.c
  ├── communication.h
  ├── models.h
  └── database.h

database.c
  ├── database.h
  └── models.h
```

### 5.2 依赖关系说明

| 依赖方向 | 说明 |
|----------|------|
| `main.c` → `app.c` | 入口创建应用实例 |
| `app.c` → `appwin.c` | 应用激活时创建主窗口 |
| `app.c` → `database.c` | 应用启动时初始化数据库 |
| `appwin.c` → 各界面模块 | 窗口初始化时注册所有页面到 GtkStack |
| 各界面模块 → `appwin.c` | 获取 GtkStack、当前用户/车辆、切换页面 |
| 各界面模块 → `communication.c` | 通过通信层获取/提交数据 |
| `communication.c` → `database.c` | 通信层封装数据库操作 |
| `route.c` → 高德 API | 路径规划时调用外部 HTTP API |

**关键设计原则**: `appwin.c/h` 是 **UI 调度中枢**，`communication.c/h` 是 **数据调度中枢**。界面模块之间不直接通信，所有交互通过 `appwin.c` 暴露的页面切换和状态访问器完成。所有数据操作通过 `communication.c` 统一封装，隔离表示层与数据层。

### 5.3 外部依赖

| 库 | 用途 | 关键 API |
|----|------|------|
| **GTK 4** | GUI 框架 | `GtkApplication`, `GtkApplicationWindow`, `GtkStack`, `GtkListBox`, `GtkProgressBar`, `GtkDrawingArea`, `GtkEntry`, `GtkButton`, `GtkHeaderBar` |
| **GLib** | 基础工具库 | `g_strdup`, `g_free`, `GPtrArray`, `g_timeout_add`, `g_file_get_contents`, `g_file_set_contents` |
| **GIO** | I/O 抽象层 | `GFile`, `GFileInfo`, `GNetworkMonitor` |
| **cairo** | 2D 图形绘制 | 电池电量指示器、充电进度可视化 |
| **json-glib** | JSON 解析 | 高德地图 API 返回数据解析 |
| **libsoup / libcurl** | HTTP 客户端 | 高德地图 API 调用 |
| **MySQL C Connector** | 数据库 | MySQL 模式的数据库连接（可选扩展） |

---

## 6. 数据流与交互流程

### 6.1 启动流程

```
main()
  │
  └─▶ ev_charging_app_new()
        │ 创建 GtkApplication
        │
        └─▶ g_application_run()
              │
              └─▶ [activate 信号]
                    │
                    └─▶ ev_charging_app_activate()
                          │
                          ├─▶ database_init()
                          │     └─ 检查/创建 CSV 文件
                          │
                          └─▶ ev_charging_app_window_new()
                                │
                                └─▶ ev_charging_app_window_init()
                                      │
                                      ├─ 创建 GtkStack
                                      ├─ 注册所有页面:
                                      │   ├─ login_page_new()
                                      │   ├─ dashboard_page_new()
                                      │   ├─ vehicle_page_new()
                                      │   ├─ route_page_new()
                                      │   ├─ charging_page_new()
                                      │   └─ battery_page_new()
                                      ├─ 加载 CSS 样式
                                      └─ 默认显示 login 页面
```

### 6.2 登录认证流程

```
用户输入手机号 + 密码 → 点击"登录"
  │
  └─▶ on_login_clicked()
        │
        ├─ 校验输入格式
        ├─▶ comm_user_login(phone, password)
        │     │
        │     └─▶ database.c: db_find_user_by_phone()
        │           │
        │           ├─ 找到用户 → 验证密码哈希
        │           │     ├─ 成功 → 返回 User*
        │           │     └─ 失败 → 返回 NULL
        │           └─ 未找到 → 返回 NULL
        │
        ├─ 登录成功:
        │   ├─▶ set_current_user(user)
        │   ├─▶ switch_page("dashboard")
        │   └─▶ dashboard_refresh()
        │
        └─ 登录失败:
            └─▶ show_message("手机号或密码错误")
```

### 6.3 车辆绑定流程

```
用户点击"添加车辆" → 输入车牌号
  │
  └─▶ on_add_vehicle_clicked()
        │
        ├─ 校验车牌号格式
        ├─▶ comm_add_vehicle(phone, plate)
        │     │
        │     └─▶ database.c: db_find_vehicle_by_plate()
        │           │
        │           ├─ 已存在 → 更新 owner_phone
        │           └─ 不存在 → 创建新车记录
        │
        ├─ 刷新车辆列表
        └─ 若为首辆车 → 自动设为当前使用
```

### 6.4 路径规划与充电桩查询流程

```
用户输入起点/终点 → 点击"规划"
  │
  └─▶ route_plan_execute(win, origin, dest)
        │
        ├─▶ comm_plan_route(origin, dest)
        │     │
        │     └─▶ call_amap_api()  (HTTP 请求)
        │           │
        │           └─▶ parse_amap_response()  (JSON 解析)
        │
        ├─ 获取 RoutePlan 结果
        ├─ 计算所需电量
        ├─▶ check_need_charge()
        │     │
        │     ├─ 不需要充电 → 显示路径信息
        │     │
        │     └─ 需要充电:
        │           └─▶ comm_query_stations_along_route()
        │                 │
        │                 └─▶ database.c: db_find_stations_by_area()
        │                       │
        │                       └─ 返回沿途充电桩列表
        │
        └─ 更新 UI: 路径信息 + 沿途充电桩列表
```

### 6.5 充电模拟流程

```
用户选择充电桩 → 选择模式 → 点击"开始充电"
  │
  └─▶ charging_simulation_start(win, station, mode)
        │
        ├─ 获取当前车辆电池状态
        ├─ 初始化模拟参数:
        │   ├─ target_level = battery_capacity (充满)
        │   ├─ current_level = battery_level
        │   ├─ power = station->power
        │   └─ rate = 0.8 元/kWh (费率)
        │
        ├─▶ g_timeout_add(1000, on_charge_tick, win)
        │     │  (每秒触发一次)
        │     │
        │     └─▶ on_charge_tick()
        │           │
        │           ├─ 计算本秒充电量: dE = power / 3600
        │           ├─ 更新电池电量: level += dE
        │           ├─ 计算累计费用: cost += dE * rate
        │           ├─ 更新进度条和UI标签
        │           │
        │           └─ 判断是否充满:
        │                 ├─ 未满 → return G_SOURCE_CONTINUE
        │                 └─ 已满:
        │                       ├─▶ save_charging_record()
        │                       ├─▶ update_progress_display()
        │                       └─ return G_SOURCE_REMOVE
```

### 6.6 页面切换流程

```
任何页面内调用 switch_page("target_page")
  │
  └─▶ ev_charging_app_window_switch_page(win, name)
        │
        ├─▶ gtk_stack_set_visible_child_name(stack, name)
        │
        ├─ 若切换到 dashboard:
        │   └─▶ dashboard_refresh(win)
        │
        ├─ 若切换到 battery:
        │   └─▶ get_battery_status(current_vehicle)
        │
        └─ 更新标题栏/导航栏状态
```

---

## 7. 项目运行方式

### 7.1 环境要求

| 依赖项 | 最低版本 | 说明 |
|--------|----------|------|
| **操作系统** | Windows 10/11 或 Linux | 支持 GTK4 的平台 |
| **GTK4** | 4.0+ | 通过 MSYS2 (Windows) 或包管理器 (Linux) 安装 |
| **GLib** | 2.66+ | 随 GTK4 安装 |
| **json-glib** | 1.6+ | JSON 解析（高德 API 响应处理） |
| **libsoup** | 3.0+ | HTTP 客户端（高德 API 调用） |
| **cairo** | 1.16+ | 图形绘制（电池电量指示器） |
| **MySQL C Connector** | 8.0+ | MySQL 数据库连接（可选） |
| **Meson** | 0.60+ | 构建系统 |
| **Ninja** | 任意 | Meson 默认后端 |
| **GCC / MinGW-w64** | 支持 C11 | C 编译器 |
| **Git** | 2.0+ | 版本管理 |

### 7.2 Windows 下环境搭建 (MSYS2)

```bash
# 1. 安装 MSYS2 (https://www.msys2.org/)

# 2. 在 MSYS2 UCRT64 终端中安装依赖
pacman -S mingw-w64-ucrt-x86_64-gtk4
pacman -S mingw-w64-ucrt-x86_64-meson
pacman -S mingw-w64-ucrt-x86_64-ninja
pacman -S mingw-w64-ucrt-x86_64-gcc
pacman -S mingw-w64-ucrt-x86_64-pkg-config
pacman -S mingw-w64-ucrt-x86_64-json-glib
pacman -S mingw-w64-ucrt-x86_64-libsoup3
pacman -S mingw-w64-ucrt-x86_64-git

# 3. 可选: MySQL 支持
pacman -S mingw-w64-ucrt-x86_64-libmysqlclient
```

### 7.3 Linux 下环境搭建

```bash
# Ubuntu / Debian
sudo apt install libgtk-4-dev meson ninja-build gcc \
  libjson-glib-dev libsoup-3.0-dev libcairo2-dev \
  git libmysqlclient-dev

# Fedora
sudo dnf install gtk4-devel meson ninja-build gcc \
  json-glib-devel libsoup3-devel cairo-devel \
  git community-mysql-devel

# Arch Linux
sudo pacman -S gtk4 meson ninja gcc \
  json-glib libsoup3 cairo \
  git mysql-connector-c
```

### 7.4 构建与运行

```bash
# 1. 克隆项目（或解压项目文件）
git clone <项目仓库地址>
cd ev-charging-system

# 2. 配置构建
meson setup builddir

# 3. 编译
meson compile -C builddir

# 4. 运行
./builddir/ev-charging-system
```

### 7.5 Meson 构建配置

`meson.build` 文件内容:

```meson
project('ev-charging-system', 'c',
  version: '1.0.0',
  default_options: ['c_std=c11', 'warning_level=2'])

# 依赖查找
gtk4_dep     = dependency('gtk4')
json_dep     = dependency('json-glib-1.0')
soup_dep     = dependency('libsoup-3.0')
cairo_dep    = dependency('cairo')
# mysql_dep  = dependency('mysqlclient', required: false)  # 可选

deps = [gtk4_dep, json_dep, soup_dep, cairo_dep]

# 源文件
sources = files(
  'main.c',
  'app.c',
  'appwin.c',
  'login.c',
  'dashboard.c',
  'vehicle.c',
  'route.c',
  'charging.c',
  'battery.c',
  'communication.c',
  'database.c',
)

executable('ev-charging-system',
           sources,
           dependencies: deps,
           win_subsystem: 'windows')
```

### 7.6 高德地图 API 配置

路径规划功能依赖高德地图 Web API，需要在代码中配置 API Key：

```c
// route.c 中配置
#define AMAP_API_KEY  "your_amap_api_key_here"
#define AMAP_DIRECTION_URL  "https://restapi.amap.com/v3/direction/driving"
#define AMAP_GEOCODE_URL    "https://restapi.amap.com/v3/geocode/geo"
```

申请步骤:
1. 注册高德开放平台账号 (https://lbs.amap.com/)
2. 创建应用，获取 API Key
3. 在 `route.c` 中替换 `AMAP_API_KEY` 宏

---

## 8. 界面设计与导航

### 8.1 页面结构

```
┌─────────────────────────────────────────────────────────┐
│  GtkHeaderBar (标题栏)                                    │
│  [返回] [页面标题]                              [退出]    │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌─────────────────────────────────────────────────────┐│
│  │                  GtkStack                           ││
│  │                                                     ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  login_page        登录/注册/找回密码         │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  dashboard_page    主界面仪表盘               │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  vehicle_page      车辆管理                   │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  route_page        路径规划                   │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  charging_page     充电/换电模拟              │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  │  ┌──────────────────────────────────────────────┐   ││
│  │  │  battery_page      电池状态                   │   ││
│  │  └──────────────────────────────────────────────┘   ││
│  └─────────────────────────────────────────────────────┘│
│                                                         │
└─────────────────────────────────────────────────────────┘
```

### 8.2 页面导航关系

```
                    ┌─────────────┐
                    │  login_page │
                    │  登录/注册    │
                    └──────┬──────┘
                           │ 登录成功
                           ▼
                    ┌─────────────┐
          ┌─────────│ dashboard   │──────────┐
          │         │   主界面     │          │
          │         └─────────────┘          │
          ▼                                  ▼
┌─────────────────┐                  ┌─────────────────┐
│  vehicle_page   │                  │   route_page    │
│   车辆管理       │                  │   路径规划       │
│                 │                  │                 │
│ ┌─────────────┐ │                  └─────────────────┘
│ │ 车辆详情页   │ │
│ └─────────────┘ │
└─────────────────┘
          │                                  │
          ▼                                  ▼
┌─────────────────┐                  ┌─────────────────┐
│  charging_page  │                  │  battery_page   │
│   充电模拟       │                  │   电池状态       │
└─────────────────┘                  └─────────────────┘
```

### 8.3 各界面详细设计

#### 登录界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 应用 Logo/标题 | GtkLabel | "新能源汽车自动充电系统" |
| 手机号输入框 | GtkEntry | 限制 11 位数字 |
| 密码输入框 | GtkEntry | 不可见字符模式 |
| 登录按钮 | GtkButton | 主操作按钮 |
| 注册链接 | GtkLinkButton | 切换到注册页面 |
| 忘记密码链接 | GtkLinkButton | 切换到找回密码页面 |

#### 注册界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 手机号输入框 | GtkEntry | 11位数字 |
| 获取验证码按钮 | GtkButton | 随机生成6位验证码 |
| 验证码输入框 | GtkEntry | 6位数字 |
| 密码输入框 | GtkEntry | 不可见字符 |
| 确认密码输入框 | GtkEntry | 不可见字符，两次一致校验 |
| 注册按钮 | GtkButton | 提交注册 |
| 返回登录链接 | GtkLinkButton | 返回登录页面 |

#### 仪表盘界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 当前车辆信息卡片 | GtkFrame | 车牌、电量、续航 |
| 功能入口网格 | GtkGrid | 4个功能按钮 |
| 最近充电记录 | GtkListBox | 最近3条记录摘要 |

#### 车辆管理界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 当前车辆卡片 | GtkFrame | 高亮显示当前使用车辆 |
| 车辆列表 | GtkListBox | 所有绑定车辆 |
| 添加车辆按钮 | GtkButton | 弹出添加对话框 |
| 车辆行控件 | GtkBox | 车牌号 + 车型 + 操作按钮 |

#### 路径规划界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 起点输入框 | GtkEntry | 支持自动获取当前位置 |
| 终点输入框 | GtkEntry | 目标地址 |
| 规划按钮 | GtkButton | 触发路径规划 |
| 结果信息区 | GtkBox | 距离、时间、电量 |
| 充电桩列表 | GtkListBox | 沿途充电桩/换电站 |
| 地图显示区 | GtkDrawingArea | 路径和充电桩可视化 |

#### 充电模拟界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 模式选择 | GtkComboBoxText | 充电/换电 |
| 充电桩选择 | GtkComboBoxText | 可选充电桩列表 |
| 电池电量指示器 | GtkProgressBar | 动态进度条 |
| 电量百分比 | GtkLabel | 数值显示 |
| 充电信息 | GtkLabel | 功率、已充电量、时间 |
| 费用显示 | GtkLabel | 实时累计费用 |
| 开始/停止按钮 | GtkButton | 控制充电 |

#### 电池状态界面

| 元素 | 类型 | 说明 |
|------|------|------|
| 电池图形指示器 | GtkDrawingArea | cairo 绘制电池图标 |
| 电量百分比 | GtkLabel | 大号数值 |
| 电池详情 | GtkFrame | 电压、温度、容量 |
| 续航预测 | GtkLabel | 剩余可行驶里程 |
| 历史里程 | GtkLabel | 历史行驶里程统计 |
| 能耗图表 | GtkDrawingArea | 近期能耗趋势 |

---

> **文档维护者**: 自动生成  
> **生成工具**: TRAE AI  
> **生成日期**: 2025-07-06