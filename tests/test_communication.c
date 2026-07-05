#include <glib.h>
#include "../src/communication.h"
#include "../src/database.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>

/* ── Test setup / teardown ──────────────────────────────────── */

static char *test_dir = NULL;

static void
test_comm_setup (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;
    test_dir = g_dir_make_tmp ("ev-charging-test-XXXXXX", NULL);
    g_assert_nonnull (test_dir);
    db_set_data_dir (test_dir);
    db_init ();
}

static void
test_comm_teardown (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;
    g_autofree char *users_path = g_build_filename (test_dir, "users.csv", NULL);
    g_autofree char *vehicles_path = g_build_filename (test_dir, "vehicles.csv", NULL);

    remove (users_path);
    remove (vehicles_path);
    rmdir (test_dir);

    g_free (test_dir);
    test_dir = NULL;

    db_set_data_dir ("data");
}

/* ── Helper: register a test user ───────────────────────────── */

static void
seed_comm_user (void)
{
    comm_user_register ("13800138000", "test123", "测试用户");
}

/* ── Helper: add a test vehicle ─────────────────────────────── */

static void
seed_comm_vehicle (void)
{
    comm_add_vehicle ("13800138000", "京A12345");
}

/* ── Password hash tests ────────────────────────────────────── */

static void
test_comm_hash_password (void)
{
    g_autofree char *hash1 = comm_hash_password ("test123");
    g_autofree char *hash2 = comm_hash_password ("test123");

    /* Same password should produce different hashes (different salts) */
    g_assert_cmpstr (hash1, !=, hash2);

    /* Format should be "salt:hash" */
    g_assert_nonnull (g_strstr_len (hash1, -1, ":"));
}

static void
test_comm_verify_password_valid (void)
{
    g_autofree char *hash = comm_hash_password ("mypassword");
    g_assert_true (comm_verify_password ("mypassword", hash));
}

static void
test_comm_verify_password_invalid (void)
{
    g_autofree char *hash = comm_hash_password ("mypassword");
    g_assert_false (comm_verify_password ("wrongpassword", hash));
}

static void
test_comm_verify_password_null (void)
{
    g_assert_false (comm_verify_password (NULL, "somehash"));
    g_assert_false (comm_verify_password ("password", NULL));
}

/* ── User register / login tests ────────────────────────────── */

static void
test_comm_register_new_user (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;
    g_assert_true (comm_user_register ("13800138000", "test123", "测试用户"));
}

static void
test_comm_register_duplicate (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    /* First register should succeed */
    g_assert_true (comm_user_register ("13800138000", "test123", "测试用户"));

    /* Second register with same phone should fail */
    g_assert_false (comm_user_register ("13800138000", "test123", "重复用户"));
}

static void
test_comm_login_success (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();

    User *user = comm_user_login ("13800138000", "test123");
    g_assert_nonnull (user);
    g_assert_cmpstr (user->username, ==, "测试用户");
    g_free (user);
}

static void
test_comm_login_wrong_password (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();

    User *user = comm_user_login ("13800138000", "wrongpassword");
    g_assert_null (user);
}

static void
test_comm_login_user_not_found (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    User *user = comm_user_login ("99999999999", "test123");
    g_assert_null (user);
}

/* ── Password update test ───────────────────────────────────── */

static void
test_comm_update_password (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();

    g_assert_true (comm_user_update_password ("13800138000", "newpassword"));

    /* Old password should fail */
    User *user = comm_user_login ("13800138000", "test123");
    g_assert_null (user);

    /* New password should succeed */
    user = comm_user_login ("13800138000", "newpassword");
    g_assert_nonnull (user);
    g_free (user);
}

/* ── Vehicle tests ──────────────────────────────────────────── */

static void
test_comm_add_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    g_assert_true (comm_add_vehicle ("13800138000", "京A12345"));
}

static void
test_comm_add_vehicle_duplicate (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    g_assert_true (comm_add_vehicle ("13800138000", "京A12345"));
    g_assert_false (comm_add_vehicle ("13800138000", "京A12345"));
}

static void
test_comm_get_vehicles (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    seed_comm_vehicle ();

    GPtrArray *vehicles = comm_get_vehicles ("13800138000");
    g_assert_nonnull (vehicles);
    g_assert_cmpint (vehicles->len, >=, 1);

    Vehicle *v = g_ptr_array_index (vehicles, 0);
    g_assert_cmpstr (v->plate_number, ==, "京A12345");

    g_ptr_array_free (vehicles, TRUE);
}

static void
test_comm_get_vehicle_info (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    seed_comm_vehicle ();

    Vehicle *v = comm_get_vehicle_info ("京A12345");
    g_assert_nonnull (v);
    g_assert_cmpstr (v->plate_number, ==, "京A12345");
    g_assert_cmpfloat (v->battery_capacity, ==, 60.0);
    g_free (v);
}

static void
test_comm_set_current_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    seed_comm_vehicle ();

    g_assert_true (comm_set_current_vehicle ("京A12345", "13800138000"));

    Vehicle *v = comm_get_vehicle_info ("京A12345");
    g_assert_nonnull (v);
    g_assert_true (v->is_current);
    g_free (v);
}

static void
test_comm_remove_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_comm_user ();
    seed_comm_vehicle ();

    g_assert_true (comm_remove_vehicle ("京A12345"));

    /* Verify removed */
    GPtrArray *vehicles = comm_get_vehicles ("13800138000");
    g_assert_cmpint (vehicles->len, ==, 0);
    g_ptr_array_free (vehicles, TRUE);
}

/* ── Phase 2 stub tests ─────────────────────────────────────── */

static void
test_comm_plan_route_stub (void)
{
    RoutePlan *plan = comm_plan_route ("北京", "上海");
    g_assert_null (plan);
}

static void
test_comm_query_stations_stub (void)
{
    GPtrArray *stations = comm_query_stations_nearby (116.0, 39.0, 50.0);
    g_assert_nonnull (stations);
    g_assert_cmpint (stations->len, ==, 0);
    g_ptr_array_free (stations, TRUE);
}

static void
test_comm_save_charging_record_stub (void)
{
    ChargingRecord rec;
    memset (&rec, 0, sizeof (rec));
    g_assert_false (comm_save_charging_record (&rec));
}

static void
test_comm_get_charging_history_stub (void)
{
    GPtrArray *history = comm_get_charging_history ("京A12345");
    g_assert_nonnull (history);
    g_assert_cmpint (history->len, ==, 0);
    g_ptr_array_free (history, TRUE);
}

/* ── Main ───────────────────────────────────────────────────── */

int
main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);

    /* Password hash */
    g_test_add_func ("/comm/hash/password",         test_comm_hash_password);
    g_test_add_func ("/comm/hash/verify_valid",     test_comm_verify_password_valid);
    g_test_add_func ("/comm/hash/verify_invalid",   test_comm_verify_password_invalid);
    g_test_add_func ("/comm/hash/verify_null",      test_comm_verify_password_null);

    /* Phase 2 stubs (no setup needed) */
    g_test_add_func ("/comm/phase2/plan_route",     test_comm_plan_route_stub);
    g_test_add_func ("/comm/phase2/query_stations", test_comm_query_stations_stub);
    g_test_add_func ("/comm/phase2/save_record",    test_comm_save_charging_record_stub);
    g_test_add_func ("/comm/phase2/charging_history", test_comm_get_charging_history_stub);

    /* Integration tests with setup/teardown */
    g_test_add ("/comm/register/new",        void, NULL, test_comm_setup, test_comm_register_new_user, test_comm_teardown);
    g_test_add ("/comm/register/duplicate",   void, NULL, test_comm_setup, test_comm_register_duplicate, test_comm_teardown);
    g_test_add ("/comm/login/success",        void, NULL, test_comm_setup, test_comm_login_success, test_comm_teardown);
    g_test_add ("/comm/login/wrong_password", void, NULL, test_comm_setup, test_comm_login_wrong_password, test_comm_teardown);
    g_test_add ("/comm/login/not_found",     void, NULL, test_comm_setup, test_comm_login_user_not_found, test_comm_teardown);
    g_test_add ("/comm/password/update",      void, NULL, test_comm_setup, test_comm_update_password, test_comm_teardown);
    g_test_add ("/comm/vehicle/add",          void, NULL, test_comm_setup, test_comm_add_vehicle, test_comm_teardown);
    g_test_add ("/comm/vehicle/duplicate",    void, NULL, test_comm_setup, test_comm_add_vehicle_duplicate, test_comm_teardown);
    g_test_add ("/comm/vehicle/get_list",     void, NULL, test_comm_setup, test_comm_get_vehicles, test_comm_teardown);
    g_test_add ("/comm/vehicle/get_info",     void, NULL, test_comm_setup, test_comm_get_vehicle_info, test_comm_teardown);
    g_test_add ("/comm/vehicle/set_current",  void, NULL, test_comm_setup, test_comm_set_current_vehicle, test_comm_teardown);
    g_test_add ("/comm/vehicle/remove",       void, NULL, test_comm_setup, test_comm_remove_vehicle, test_comm_teardown);

    return g_test_run ();
}