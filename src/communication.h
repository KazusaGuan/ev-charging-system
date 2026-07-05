#pragma once

#include "models.h"

/**
 * comm_hash_password:
 * @password: 明文密码
 *
 * 使用 SHA-256 + 随机盐值对密码进行哈希。
 * 返回格式为 "salt:hash" 的字符串，调用者负责释放。
 */
char *comm_hash_password (const char *password);

/**
 * comm_verify_password:
 * @password: 明文密码
 * @stored: 存储的 "salt:hash" 格式哈希
 *
 * 验证明文密码是否与存储的哈希匹配。
 * 返回 TRUE 表示匹配。
 */
gboolean comm_verify_password (const char *password, const char *stored);

/* ── Phase 1: User & Vehicle operations ─────────────────────── */

/**
 * comm_user_login:
 * @phone: 手机号
 * @password: 明文密码
 *
 * 验证用户登录凭据。
 * 返回 User* 表示成功（调用者负责释放），返回 NULL 表示失败。
 */
User *comm_user_login (const char *phone, const char *password);

/**
 * comm_user_register:
 * @phone: 手机号
 * @password: 明文密码
 * @username: 用户名
 *
 * 注册新用户。密码自动哈希存储。
 * 返回 TRUE 表示注册成功，FALSE 表示失败（如手机号已存在）。
 */
gboolean comm_user_register (const char *phone, const char *password,
                              const char *username);

/**
 * comm_user_update_password:
 * @phone: 手机号
 * @new_password: 新明文密码
 *
 * 更新用户密码。
 * 返回 TRUE 表示更新成功。
 */
gboolean comm_user_update_password (const char *phone,
                                     const char *new_password);

/**
 * comm_get_vehicles:
 * @phone: 车主手机号
 *
 * 获取用户绑定的所有车辆。
 * 返回 Vehicle* 的 GPtrArray（可能为空），调用者负责释放。
 */
GPtrArray *comm_get_vehicles (const char *phone);

/**
 * comm_add_vehicle:
 * @phone: 车主手机号
 * @plate: 车牌号
 *
 * 为用户绑定一辆车。若车辆已存在则更新 owner_phone。
 * 返回 TRUE 表示绑定成功。
 */
gboolean comm_add_vehicle (const char *phone, const char *plate);

/**
 * comm_remove_vehicle:
 * @plate: 车牌号
 *
 * 解绑车辆，从系统中移除。
 * 返回 TRUE 表示解绑成功。
 */
gboolean comm_remove_vehicle (const char *plate);

/**
 * comm_get_vehicle_info:
 * @plate: 车牌号
 *
 * 获取车辆详细信息。
 * 返回 Vehicle*（调用者负责释放），未找到返回 NULL。
 */
Vehicle *comm_get_vehicle_info (const char *plate);

/**
 * comm_set_current_vehicle:
 * @plate: 车牌号
 * @phone: 车主手机号
 *
 * 将指定车辆设置为用户的当前使用车辆。
 * 返回 TRUE 表示设置成功。
 */
gboolean comm_set_current_vehicle (const char *plate, const char *phone);

/* ── Phase 2 reserved interfaces (stub returns) ─────────────── */

/**
 * comm_plan_route:
 * @origin: 起点地址
 * @dest: 终点地址
 *
 * Phase 1: 返回 NULL（功能未实现）。
 * Phase 2: 调用高德地图 API 进行路径规划。
 */
RoutePlan *comm_plan_route (const char *origin, const char *dest);

/**
 * comm_query_stations_nearby:
 * @lon: 经度
 * @lat: 纬度
 * @radius: 搜索半径 (km)
 *
 * Phase 1: 返回空 GPtrArray。
 * Phase 2: 查询附近充电桩。
 */
GPtrArray *comm_query_stations_nearby (double lon, double lat, double radius);

/**
 * comm_query_stations_along_route:
 * @plan: 路径规划结果
 *
 * Phase 1: 返回空 GPtrArray。
 * Phase 2: 查询沿途充电桩。
 */
GPtrArray *comm_query_stations_along_route (RoutePlan *plan);

/**
 * comm_get_battery_status:
 * @plate: 车牌号
 * @out_vehicle: 输出参数，返回车辆信息（含电池状态）
 *
 * Phase 1: 从 CSV 读取车辆电池数据。
 * Phase 2: 对接真实车机获取实时电池状态。
 */
gboolean comm_get_battery_status (const char *plate, Vehicle **out_vehicle);

/**
 * comm_save_charging_record:
 * @rec: 充电记录
 *
 * Phase 1: 返回 FALSE。
 * Phase 2: 保存充电记录到数据库。
 */
gboolean comm_save_charging_record (ChargingRecord *rec);

/**
 * comm_get_charging_history:
 * @plate: 车牌号
 *
 * Phase 1: 返回空 GPtrArray。
 * Phase 2: 查询充电历史记录。
 */
GPtrArray *comm_get_charging_history (const char *plate);