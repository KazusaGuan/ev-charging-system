#pragma once

#include <glib.h>
#include <time.h>

/* ── CSV common constants ───────────────────────────────────── */

#define CSV_DELIMITER    ','
#define CSV_QUOTE        '"'
#define CSV_NEWLINE      "\n"

/* ── User model ─────────────────────────────────────────────── */

#define USER_FIELD_COUNT  6

typedef struct {
    char    phone[12];          /* 手机号 (11位数字) */
    char    password_hash[129]; /* 密码: "salt:sha256hex" 格式 (32+1+64=97 + null) */
    char    username[64];       /* 用户名 */
    char    id_number[19];      /* 身份证号 */
    time_t  created_at;         /* 注册时间戳 */
    int     vehicle_count;      /* 绑定车辆数 */
} User;

/* ── Vehicle model ──────────────────────────────────────────── */

#define VEHICLE_FIELD_COUNT  11

typedef struct {
    char    vin[18];            /* 车辆识别码 (VIN) */
    char    plate_number[16];   /* 车牌号 */
    char    brand[32];          /* 品牌 */
    char    model[64];          /* 车型 */
    double  battery_capacity;   /* 电池容量 (kWh) */
    double  battery_level;      /* 当前电量 (kWh) */
    double  battery_percent;    /* 电量百分比 (0-100) */
    double  odometer;           /* 总里程 (km) */
    double  efficiency;         /* 能耗效率 (kWh/100km) */
    char    owner_phone[12];    /* 所属用户手机号 */
    gboolean is_current;        /* 是否为当前使用车辆 */
} Vehicle;

/* ── Phase 2 reserved models ────────────────────────────────── */

#define STATION_FIELD_COUNT  9

typedef struct {
    char    station_id[32];     /* 充电桩ID */
    char    name[64];           /* 充电站名称 */
    double  longitude;          /* 经度 */
    double  latitude;           /* 纬度 */
    char    address[256];       /* 地址 */
    double  power;              /* 功率 (kW) */
    int     total_ports;        /* 总端口数 */
    int     available_ports;    /* 可用端口数 */
    int     type;               /* 0=充电桩, 1=换电站 */
} ChargingStation;

#define RECORD_FIELD_COUNT  10

typedef struct {
    int     record_id;          /* 记录ID */
    char    plate_number[16];   /* 车牌号 */
    char    station_id[32];     /* 充电桩ID */
    time_t  start_time;         /* 开始时间 */
    time_t  end_time;           /* 结束时间 */
    double  energy_charged;     /* 充电量 (kWh) */
    double  cost;               /* 费用 (元) */
    double  start_level;        /* 起始电量 (kWh) */
    double  end_level;          /* 结束电量 (kWh) */
    int     type;               /* 0=充电, 1=换电 */
} ChargingRecord;

typedef struct {
    char    origin[256];        /* 起点 */
    char    destination[256];   /* 终点 */
    double  total_distance;     /* 总距离 (km) */
    double  estimated_time;     /* 预计时间 (min) */
    double  energy_required;    /* 所需电量 (kWh) */
    int     need_charge;        /* 是否需要中途充电 */
    GPtrArray *stations;        /* 沿途充电桩列表 (ChargingStation*) */
} RoutePlan;

/* ── CSV utility function declarations ──────────────────────── */

/**
 * csv_escape_field:
 * @field: 原始字段值
 *
 * 对包含逗号、双引号或换行符的字段进行 CSV 标准转义。
 * 返回新分配的字符串，调用者负责释放。
 */
char *csv_escape_field (const char *field);

/**
 * csv_unescape_field:
 * @field: 被转义的字段值
 *
 * 反转义 CSV 转义字段，还原原始值。
 * 返回新分配的字符串，调用者负责释放。
 */
char *csv_unescape_field (const char *field);

/**
 * csv_parse_line:
 * @line: CSV 行字符串
 * @field_count: 期望的字段数
 *
 * 将 CSV 行解析为字符串数组。
 * 返回新分配的字符串数组（长度 = field_count + 1，以 NULL 结尾），调用者负责释放。
 */
char **csv_parse_line (const char *line, int field_count);

/**
 * csv_format_line:
 * @fields: 字段字符串数组（以 NULL 结尾）
 *
 * 将字段数组格式化为 CSV 行字符串。
 * 返回新分配的字符串，调用者负责释放。
 */
char *csv_format_line (char **fields);

/* ── Validation utility functions ───────────────────────────── */

/**
 * validate_phone:
 * @phone: 手机号字符串
 *
 * 校验手机号格式：必须有且仅有 11 位数字。
 * 返回 TRUE 表示格式正确。
 */
gboolean validate_phone (const char *phone);

/**
 * validate_password:
 * @password: 密码字符串
 *
 * 校验密码强度：长度至少为 6 位。
 * 返回 TRUE 表示密码有效。
 */
gboolean validate_password (const char *password);

/**
 * generate_verification_code:
 *
 * 生成 6 位随机数字验证码（模拟短信验证码）。
 * 返回新分配的字符串，调用者负责释放。
 */
char *generate_verification_code (void);