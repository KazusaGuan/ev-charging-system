#pragma once

#include "models.h"

/**
 * db_set_data_dir:
 * @dir: 数据目录的绝对路径
 *
 * 设置 CSV 数据文件所在的目录路径。
 * 默认使用程序运行目录下的 "data/" 子目录。
 * 测试时可通过此函数注入临时目录。
 */
void db_set_data_dir (const char *dir);

/**
 * db_get_data_dir:
 *
 * 获取当前数据目录路径。
 * 返回内部字符串，不可修改或释放。
 */
const char *db_get_data_dir (void);

/**
 * db_init:
 *
 * 初始化数据层：检查并创建必要的 CSV 文件（含表头）。
 * 若文件已存在则保留原有数据。
 * 返回 TRUE 表示初始化成功。
 */
gboolean db_init (void);

/* ── User CRUD ──────────────────────────────────────────────── */

/**
 * db_read_users:
 * @out_users: 输出参数，返回 User* 的 GPtrArray
 *
 * 从 CSV 文件读取所有用户数据。
 * 返回 TRUE 表示读取成功，调用者负责释放 @out_users。
 */
gboolean db_read_users (GPtrArray **out_users);

/**
 * db_write_users:
 * @users: User* 的 GPtrArray
 *
 * 将所有用户数据写入 CSV 文件。
 * 返回 TRUE 表示写入成功。
 */
gboolean db_write_users (GPtrArray *users);

/**
 * db_find_user_by_phone:
 * @phone: 手机号
 *
 * 按手机号查找用户。
 * 返回找到的 User 指针（内部数据，不可释放），未找到返回 NULL。
 */
User *db_find_user_by_phone (const char *phone);

/**
 * db_append_user:
 * @user: 要追加的用户
 *
 * 向 CSV 文件追加一个新用户。
 * 返回 TRUE 表示追加成功。
 */
gboolean db_append_user (User *user);

/**
 * db_update_user:
 * @user: 更新后的用户数据
 *
 * 更新指定手机号的用户信息。
 * 返回 TRUE 表示更新成功。
 */
gboolean db_update_user (User *user);

/* ── Vehicle CRUD ───────────────────────────────────────────── */

/**
 * db_read_vehicles:
 * @out_vehicles: 输出参数，返回 Vehicle* 的 GPtrArray
 *
 * 从 CSV 文件读取所有车辆数据。
 * 返回 TRUE 表示读取成功，调用者负责释放 @out_vehicles。
 */
gboolean db_read_vehicles (GPtrArray **out_vehicles);

/**
 * db_write_vehicles:
 * @vehicles: Vehicle* 的 GPtrArray
 *
 * 将所有车辆数据写入 CSV 文件。
 * 返回 TRUE 表示写入成功。
 */
gboolean db_write_vehicles (GPtrArray *vehicles);

/**
 * db_find_vehicles_by_owner:
 * @phone: 车主手机号
 *
 * 按车主手机号查找所有绑定车辆。
 * 返回 Vehicle* 的 GPtrArray（可能为空），调用者负责释放。
 */
GPtrArray *db_find_vehicles_by_owner (const char *phone);

/**
 * db_find_vehicle_by_plate:
 * @plate: 车牌号
 *
 * 按车牌号查找车辆。
 * 返回找到的 Vehicle 指针（内部数据，不可释放），未找到返回 NULL。
 */
Vehicle *db_find_vehicle_by_plate (const char *plate);

/**
 * db_append_vehicle:
 * @vehicle: 要追加的车辆
 *
 * 向 CSV 文件追加一辆新车。
 * 返回 TRUE 表示追加成功。
 */
gboolean db_append_vehicle (Vehicle *vehicle);

/**
 * db_remove_vehicle:
 * @plate: 要删除的车牌号
 *
 * 从 CSV 文件中删除指定车辆。
 * 返回 TRUE 表示删除成功。
 */
gboolean db_remove_vehicle (const char *plate);

/**
 * db_update_vehicle:
 * @vehicle: 更新后的车辆数据
 *
 * 更新指定车牌号的车辆信息。
 * 返回 TRUE 表示更新成功。
 */
gboolean db_update_vehicle (Vehicle *vehicle);