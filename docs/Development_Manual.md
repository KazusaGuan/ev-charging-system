# 新能源汽车自动充电系统 — 开发手册

## 一、数据流说明

### 1.1 整体架构

```
┌─────────────────────────────────────────────────────┐
│                     UI 层 (GTK4)                      │
│  login.c  │  dashboard.c  │  vehicle.c               │
│  (登录/注册/找回密码)  (仪表盘)  (车辆管理)              │
└──────────────┬──────────────────────────────────────┘
               │ 调用 comm_* 函数
               ▼
┌─────────────────────────────────────────────────────┐
│                  业务逻辑层 (communication.c)           │
│  密码哈希/验证  │  用户注册/登录  │  车辆绑定/解绑/查询    │
│  路径规划(stub) │  充电模拟(stub) │  电池状态(CSV)       │
└──────────────┬──────────────────────────────────────┘
               │ 调用 db_* 函数
               ▼
┌─────────────────────────────────────────────────────┐
│                  数据层 (database.c)                   │
│  CSV 文件读写  │  字段解析/格式化  │  验证码生成         │
└──────────────┬──────────────────────────────────────┘
               │ 读写 CSV 文件
               ▼
┌─────────────────────────────────────────────────────┐
│              持久化存储 (data/ 目录)                    │
│         users.csv            vehicles.csv            │
└─────────────────────────────────────────────────────┘
```

### 1.2 用户注册数据流

```
用户输入手机号、密码
  → on_register_clicked() [login.c]
    → 校验手机号格式 (validate_phone)
    → 校验验证码 (比对 current_code)
    → 校验密码长度 (validate_password)
    → 校验两次密码一致
    → comm_user_register() [communication.c]
      → db_find_user_by_phone() 检查是否已注册
      → comm_hash_password() 生成 salt:hash
      → db_append_user() [database.c]
        → 读取 users.csv 全部内容
        → 追加新用户行到末尾
        → 写回 users.csv
```

### 1.3 用户登录数据流

```
用户输入手机号、密码
  → on_login_clicked() [login.c]
    → comm_user_login() [communication.c]
      → db_find_user_by_phone() 查找用户
      → comm_verify_password() 提取 salt，重新计算 SHA-256 比对
      → 返回 User* 或 NULL
    → 成功：ev_charging_app_window_set_current_user() 保存用户
    → 切换到 dashboard 页面
```

### 1.4 车辆管理数据流

**添加车辆**：
```
用户输入车牌号
  → comm_add_vehicle() [communication.c]
    → db_find_vehicle_by_plate() 检查是否已存在
    → 如已存在且 owner 不同 → 更新 owner
    → 如不存在 → 创建新 Vehicle（默认电池 60kWh/100%）
    → db_append_vehicle() 写入 vehicles.csv
```

**设置当前车辆**：
```
用户点击"设为当前"
  → comm_set_current_vehicle() [communication.c]
    → db_find_vehicles_by_owner() 获取该用户所有车辆
    → 遍历将所有 is_current 设为 FALSE
    → db_find_vehicle_by_plate() 获取目标车辆
    → 将目标车辆 is_current 设为 TRUE
    → db_update_vehicle() 全量写回 vehicles.csv
```

### 1.5 密码存储格式

密码以 `salt_hex:sha256_hex` 格式存储，例如：

```
a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6:9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08
```

- salt 为 16 字节随机二进制数据，hex 编码为 32 字符
- 每次注册/修改密码时 salt 随机生成，同一密码不同用户 hash 不同

### 1.6 CSV 文件格式

**users.csv**：
```
phone,password_hash,username,id_number,created_at,vehicle_count
13800138000,a1b2...:9f86...,测试用户,,1750000000,0
```

**vehicles.csv**：
```
vin,plate_number,brand,model,battery_capacity,battery_level,battery_percent,odometer,efficiency,owner_phone,is_current
,京A12345,比亚迪,汉EV,76.90,60.00,78.00,0.00,15.00,13800138000,1
```

---

## 二、用户交互方式说明

### 2.1 页面导航

系统采用 GtkStack 实现页面切换，共三个主页面：

| 页面 | GtkStack 名称 | 对应文件 | 功能 |
|------|--------------|----------|------|
| 登录页 | `login` | `login.c` | 登录/注册/找回密码（内部 GtkStack 管理三个子页面） |
| 仪表盘 | `dashboard` | `dashboard.c` | 车辆概要、功能入口网格、退出登录 |
| 车辆管理 | `vehicle` | `vehicle.c` | 当前车辆卡片、已绑定车辆列表、添加/解绑 |

页面切换由 `ev_charging_app_window_switch_page()` 在 `appwin.c` 中统一管理，切换时自动：
- 更新标题栏标题
- 触发目标页面的 refresh 函数

### 2.2 登录页面交互

登录页内部使用 GtkStack 包含三个子页面，通过按钮切换：

| 子页面 | GtkStack 名称 | 交互元素 |
|--------|--------------|----------|
| 登录表单 | `login_form` | 手机号输入框、密码输入框、"登录"按钮、"注册新账号"链接、"忘记密码"链接 |
| 注册表单 | `register_form` | 手机号输入框、"获取验证码"按钮、验证码输入框、密码输入框、确认密码输入框、"注册"按钮、"返回登录"链接 |
| 找回密码 | `recovery_form` | 手机号输入框、"获取验证码"按钮、验证码输入框、新密码输入框、"重置密码"按钮、"返回登录"链接 |

**验证码获取**：点击"获取验证码"后，6 位随机数字验证码直接显示在页面下方的消息标签中（格式："验证码已发送（模拟）: 472819"），用户需手动填入验证码输入框。

**注册流程**：输入手机号 → 获取验证码 → 填入验证码 → 输入密码 → 确认密码 → 点击注册 → 成功后自动跳转到登录表单。

**找回密码流程**：输入手机号 → 获取验证码（系统先检查该手机号是否已注册） → 填入验证码 → 输入新密码 → 点击重置 → 成功后自动跳转到登录表单。

### 2.3 仪表盘页面交互

| 交互元素 | 行为 |
|----------|------|
| 车辆概要卡片 | 显示当前车辆的车牌号、电量和预估续航里程 |
| "车辆管理"按钮 | 切换到车辆管理页面（功能可用） |
| "路径规划"按钮 | 提示"功能开发中"（Phase 2 预留） |
| "充电模拟"按钮 | 提示"功能开发中"（Phase 2 预留） |
| "电池状态"按钮 | 提示"功能开发中"（Phase 2 预留） |
| "退出登录"按钮 | 清除当前用户和车辆信息，返回登录页面 |

### 2.4 车辆管理页面交互

| 交互元素 | 行为 |
|----------|------|
| 当前车辆卡片 | 蓝色高亮显示当前使用车辆的车牌、型号、电量（如无当前车辆则隐藏） |
| 已绑定车辆列表 | 每行显示车牌号、型号、电量百分比，带"设为当前"和"解绑"按钮 |
| "设为当前"按钮 | 将指定车辆标记为当前使用车辆，其他车辆自动取消标记 |
| "解绑"按钮 | 从用户账户中移除该车辆，若解绑的是当前车辆则自动清除 |
| "添加车辆"按钮 | 弹出对话框，输入车牌号后确认添加 |
| "返回"按钮 | 返回仪表盘页面 |

### 2.5 状态栏消息

主窗口底部有状态栏，通过 `ev_charging_app_window_show_message()` 显示操作反馈消息（如"车辆添加成功""解绑失败"等），消息显示 3 秒后自动清除。

---

## 三、文件模块管理

### 3.1 项目目录结构

```
ev-charging-system/
├── meson.build                 # 顶层构建配置
├── meson_options.txt           # 构建选项（-Dbuild_tests）
├── src/                        # 源代码目录
│   ├── main.c                  # 程序入口
│   ├── app.h / app.c           # GtkApplication 子类
│   ├── appwin.h / appwin.c     # 主窗口（GtkStack 页面切换）
│   ├── models.h                # 数据模型 + CSV 工具声明
│   ├── database.h / database.c # 数据层（CSV 读写）
│   ├── communication.h / communication.c # 业务逻辑层
│   ├── login.h / login.c       # 登录/注册/找回密码页面
│   ├── dashboard.h / dashboard.c # 仪表盘页面
│   └── vehicle.h / vehicle.c   # 车辆管理页面
├── tests/                      # 测试目录
│   ├── meson.build             # 测试构建配置
│   ├── test_csv_helpers.c      # CSV 工具函数测试（27 用例）
│   ├── test_models.c           # 数据模型测试（7 用例）
│   ├── test_database.c         # 数据层 CRUD 测试（13 用例）
│   └── test_communication.c    # 业务逻辑层测试（20 用例）
├── css/
│   └── style.css               # 全局 CSS 样式表
├── data/
│   ├── users.csv               # 用户数据文件（含表头）
│   └── vehicles.csv            # 车辆数据文件（含表头）
├── docs/
│   └── Phase2_Implementation_Guide.md # Phase 2 实施指导文档
└── builddir/                   # 构建输出目录
    ├── ev-charging-system.exe  # 主程序可执行文件
    └── tests/                  # 测试可执行文件
```

### 3.2 模块依赖关系

```
main.c
  └── app.c (app.h)
        └── appwin.c (appwin.h)
              ├── login.c (login.h)
              │     ├── communication.h
              │     │     └── database.h → models.h
              │     └── database.h → models.h
              ├── dashboard.c (dashboard.h)
              │     └── communication.h
              └── vehicle.c (vehicle.h)
                    └── communication.h
```

**依赖方向**：UI 层 → 业务逻辑层 → 数据层 → models.h（单向依赖，无循环）

### 3.3 构建配置

**meson.build（顶层）**：
- 项目名：`ev-charging-system`
- 语言：C，标准 C11
- 编译选项：`-DPHASE1_ONLY`（Phase 1 条件编译标志）
- 依赖：`gtk4`（版本 >= 4.0）
- 子系统：Windows（无控制台窗口）
- 测试子项目：由 `meson_options.txt` 中的 `build_tests` 选项控制

**tests/meson.build**：
- 每个测试文件编译为独立的可执行文件
- 链接所需的源文件（database.c 和/或 communication.c）
- 工作目录指向测试文件所在目录

### 3.4 数据文件管理

- 数据文件位于 `data/` 目录，相对于可执行文件的工作目录
- `db_init()` 在程序启动时自动创建 `data/` 目录和 CSV 文件（含表头）
- 若文件已存在则跳过创建，不覆盖现有数据
- 测试使用 `db_set_data_dir()` 切换到临时目录，避免污染正式数据

---

## 四、函数功能介绍

### 4.1 数据层 — database.c / database.h

| 函数 | 功能 |
|------|------|
| `db_set_data_dir(dir)` | 设置 CSV 数据文件的存储目录路径 |
| `db_get_data_dir()` | 返回当前数据目录路径（默认 "data"） |
| `db_init()` | 初始化数据层：创建 data/ 目录，确保 users.csv 和 vehicles.csv 存在并包含表头 |
| `db_read_users(out_users)` | 从 users.csv 读取所有用户记录，返回 GPtrArray\<User\> |
| `db_write_users(users)` | 将 GPtrArray\<User\> 全量写入 users.csv |
| `db_find_user_by_phone(phone)` | 按手机号精确查找用户，返回 User 副本（调用者负责释放） |
| `db_append_user(user)` | 将新用户追加到 users.csv 末尾 |
| `db_update_user(user)` | 全量替换 users.csv 中匹配手机号的用户记录 |
| `db_read_vehicles(out_vehicles)` | 从 vehicles.csv 读取所有车辆记录 |
| `db_write_vehicles(vehicles)` | 将 GPtrArray\<Vehicle\> 全量写入 vehicles.csv |
| `db_find_vehicles_by_owner(phone)` | 按车主手机号查找所有绑定车辆，返回副本列表 |
| `db_find_vehicle_by_plate(plate)` | 按车牌号精确查找车辆，返回 Vehicle 副本 |
| `db_append_vehicle(vehicle)` | 将新车辆追加到 vehicles.csv 末尾 |
| `db_remove_vehicle(plate)` | 从 vehicles.csv 删除指定车牌号的车辆 |
| `db_update_vehicle(vehicle)` | 全量替换 vehicles.csv 中匹配车牌号的车辆记录 |

**CSV 工具函数**（也在 database.c 中实现）：

| 函数 | 功能 |
|------|------|
| `csv_escape_field(field)` | 对包含逗号、引号或换行的字段加双引号包裹并转义内部引号 |
| `csv_unescape_field(field)` | 去除字段的外层双引号，还原转义的引号 |
| `csv_parse_line(line, field_count)` | 将一行 CSV 文本解析为字符串数组，支持引号字段和逗号分隔 |
| `csv_format_line(fields)` | 将字符串数组组装为 CSV 行，自动对需要转义的字段加引号 |
| `validate_phone(phone)` | 校验是否 11 位纯数字手机号 |
| `validate_password(password)` | 校验密码长度是否 >= 6 |
| `generate_verification_code()` | 生成 6 位随机数字字符串（000000-999999） |

### 4.2 业务逻辑层 — communication.c / communication.h

| 函数 | 功能 |
|------|------|
| `comm_hash_password(password)` | 生成 16 字节随机盐，计算 SHA-256(salt+password)，返回 "salt_hex:hash" 格式字符串 |
| `comm_verify_password(password, stored)` | 从存储的 "salt:hash" 中提取盐值，重新计算 hash 并比对 |
| `comm_user_login(phone, password)` | 查找用户并验证密码，成功返回 User*，失败返回 NULL |
| `comm_user_register(phone, password, username)` | 检查手机号唯一性，密码哈希后创建用户 |
| `comm_user_update_password(phone, new_password)` | 查找用户，生成新哈希，更新用户记录 |
| `comm_get_vehicles(phone)` | 获取指定用户的所有绑定车辆列表 |
| `comm_add_vehicle(phone, plate)` | 为用户绑定车辆：若车辆已存在则更新 owner，否则创建新车辆记录（默认电池 60kWh/100%） |
| `comm_remove_vehicle(plate)` | 解绑并删除指定车辆 |
| `comm_get_vehicle_info(plate)` | 获取车辆详细信息（电池容量、当前电量、续航等） |
| `comm_set_current_vehicle(plate, phone)` | 先清除该用户所有车辆的"当前"标记，再将目标车辆设为当前 |
| `comm_get_battery_status(plate, out_vehicle)` | Phase 1 实现：从 CSV 读取车辆电池数据 |
| `comm_plan_route(origin, dest)` | Phase 2 stub：返回 NULL |
| `comm_query_stations_nearby(lon, lat, radius)` | Phase 2 stub：返回空数组 |
| `comm_query_stations_along_route(plan)` | Phase 2 stub：返回空数组 |
| `comm_save_charging_record(rec)` | Phase 2 stub：返回 FALSE |
| `comm_get_charging_history(plate)` | Phase 2 stub：返回空数组 |

### 4.3 UI 层 — app.c / app.h

| 函数 | 功能 |
|------|------|
| `ev_charging_app_new()` | 创建 GtkApplication 实例，设置 application-id 为 "org.evcharging.app" |

**内部流程**：`activate` 回调中依次调用 `db_init()` 初始化数据层，然后创建并显示主窗口。

### 4.4 UI 层 — appwin.c / appwin.h

| 函数 | 功能 |
|------|------|
| `ev_charging_app_window_new(app)` | 创建主窗口实例 |
| `ev_charging_app_window_get_stack(win)` | 返回内部 GtkStack 页面容器 |
| `ev_charging_app_window_switch_page(win, name)` | 切换到指定页面（"login"/"dashboard"/"vehicle"），自动更新标题栏并触发页面刷新 |
| `ev_charging_app_window_get_current_user(win)` | 获取当前登录用户（User 副本） |
| `ev_charging_app_window_set_current_user(win, user)` | 设置当前登录用户，内部 g_memdup2 复制 |
| `ev_charging_app_window_get_current_vehicle(win)` | 获取当前选中车辆（Vehicle 副本） |
| `ev_charging_app_window_set_current_vehicle(win, vehicle)` | 设置当前选中车辆，内部 g_memdup2 复制 |
| `ev_charging_app_window_show_message(win, msg)` | 在底部状态栏显示消息，3 秒后自动清除 |

**初始化流程**（`ev_charging_app_window_init`）：
1. 设置窗口标题 "新能源汽车自动充电系统"，默认大小 800x600
2. 创建标题栏（header bar），包含标题标签
3. 创建 GtkStack 容器，添加三个子页面：login、dashboard、vehicle
4. 创建底部状态栏
5. 加载 `css/style.css` 样式表
6. 默认显示 login 页面

### 4.5 UI 层 — login.c / login.h

| 函数 | 功能 |
|------|------|
| `login_page_new(win)` | 创建登录页面，内部 GtkStack 包含三个子页面（login_form / register_form / recovery_form），默认显示登录表单 |

**登录表单**（`build_login_form`）：
- 手机号输入框（最多 11 位）
- 密码输入框（隐藏显示）
- "登录"按钮 → 调用 `comm_user_login()`，成功切换到仪表盘
- "注册新账号"链接 → 切换到注册表单
- "忘记密码"链接 → 切换到找回密码表单

**注册表单**（`build_register_form`）：
- 手机号输入框
- "获取验证码"按钮 → 生成 6 位验证码并显示在消息标签
- 验证码输入框（最多 6 位）
- 密码输入框和确认密码输入框
- "注册"按钮 → 校验手机号、验证码、密码一致性，调用 `comm_user_register()`
- "返回登录"链接

**找回密码表单**（`build_recovery_form`）：
- 手机号输入框
- "获取验证码"按钮 → 先检查手机号是否已注册，再发送验证码
- 验证码输入框
- 新密码输入框
- "重置密码"按钮 → 调用 `comm_user_update_password()`
- "返回登录"链接

### 4.6 UI 层 — dashboard.c / dashboard.h

| 函数 | 功能 |
|------|------|
| `dashboard_page_new(win)` | 创建仪表盘页面：欢迎标签、车辆概要卡片、2x2 功能入口网格、退出登录按钮 |
| `dashboard_refresh(win)` | 刷新页面：更新欢迎信息（显示用户名）、更新车辆概要（车牌/电量/续航） |

**车辆概要卡片**：显示当前车辆的车牌号、电量百分比、预估续航里程（计算公式：`battery_level / efficiency * 100`）。

**功能入口网格**（2x2）：
| 功能 | 按钮 | 状态 |
|------|------|------|
| 车辆管理 | "管理车辆" → 切换到 vehicle 页面 | 可用 |
| 路径规划 | "规划路线" → 提示"功能开发中" | Phase 2 |
| 充电模拟 | "开始充电" → 提示"功能开发中" | Phase 2 |
| 电池状态 | "查看详情" → 提示"功能开发中" | Phase 2 |

### 4.7 UI 层 — vehicle.c / vehicle.h

| 函数 | 功能 |
|------|------|
| `vehicle_page_new(win)` | 创建车辆管理页面：标题、当前车辆高亮卡片、已绑定车辆列表、添加/返回按钮 |
| `vehicle_page_refresh(win)` | 刷新页面：重新加载当前车辆卡片和车辆列表 |

**当前车辆卡片**：蓝色高亮边框，显示车牌号、型号、电池容量和电量。

**车辆列表**：每行显示车牌号、型号、电量百分比，附带两个操作按钮：
- "设为当前" → 调用 `comm_set_current_vehicle()`
- "解绑" → 调用 `comm_remove_vehicle()`，若解绑的是当前车辆则自动清除

**添加车辆对话框**：弹出独立窗口，输入车牌号后确认，调用 `comm_add_vehicle()`。

### 4.8 数据模型 — models.h

| 结构体 | 字段 | 用途 |
|--------|------|------|
| `User` | phone(12), password_hash(129), username(64), id_number(19), created_at, vehicle_count | 用户账户信息 |
| `Vehicle` | vin(18), plate_number(16), brand(32), model(32), battery_capacity, battery_level, battery_percent, odometer, efficiency, owner_phone(12), is_current | 车辆信息与电池状态 |
| `ChargingStation` | station_id(32), name(64), longitude, latitude, address(128), power, total_ports, available_ports, type(16) | Phase 2 预留：充电桩 |
| `ChargingRecord` | record_id(32), plate_number(16), station_id(32), start_time, end_time, energy_charged, cost, start_level, end_level, type(16) | Phase 2 预留：充电记录 |
| `RoutePlan` | origin(128), destination(128), total_distance, estimated_time, energy_required, polyline(4096), need_charge | Phase 2 预留：路径规划结果 |

---

## 五、测试覆盖

| 测试套件 | 文件 | 用例数 | 覆盖范围 |
|----------|------|--------|----------|
| csv-helpers | `tests/test_csv_helpers.c` | 27 | 字段转义/反转义、行解析/格式化、手机号校验、密码校验、验证码生成 |
| models | `tests/test_models.c` | 7 | User/Vehicle/ChargingStation/ChargingRecord/RoutePlan 的创建和深拷贝 |
| database | `tests/test_database.c` | 13 | 初始化、用户 CRUD（增/查/改）、车辆 CRUD（增/查/改/删） |
| communication | `tests/test_communication.c` | 20 | 密码哈希/验证、注册/登录、密码修改、车辆增删改查、Phase 2 stub 验证 |

运行测试：
```powershell
meson test -C builddir --verbose
```

---

## 六、关键设计决策

| 决策 | 说明 |
|------|------|
| **CSV 存储** | 使用纯文本 CSV 文件，零外部依赖，方便调试和迁移 |
| **SHA-256 + 随机盐** | 每次注册/修改密码生成新盐值，同一密码存储不同 hash |
| **GtkStack 页面导航** | 三页面（login/dashboard/vehicle）通过 GtkStack 切换，无需创建新窗口 |
| **内部 GtkStack 子页面** | 登录页内部再用 GtkStack 管理三个表单（登录/注册/找回密码），避免页面跳转 |
| **Phase 2 stub 函数** | communication.h 已声明 6 个 Phase 2 接口，返回 NULL 或空数组，编译通过 |
| **-DPHASE1_ONLY 编译宏** | 标记当前为 Phase 1，Phase 2 实现时移除 |
| **独立测试可执行文件** | 每个测试文件编译为独立 exe，使用临时目录避免污染正式数据 |
| **数据目录自动创建** | ensure_file 在写入前自动调用 g_mkdir_with_parents 创建父目录 |