#include <glib.h>
#include "../src/database.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>

/* ── Test setup / teardown ──────────────────────────────────── */

static char *test_dir = NULL;

static void
test_db_setup (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    test_dir = g_dir_make_tmp ("ev-charging-test-XXXXXX", NULL);
    g_assert_nonnull (test_dir);
    db_set_data_dir (test_dir);
    db_init ();
}

static void
test_db_teardown (void *fixture, const void *test_data)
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

/* ── Helper: create a test user ─────────────────────────────── */

static void
seed_test_user (void)
{
    User user;
    memset (&user, 0, sizeof (User));
    g_strlcpy (user.phone, "13800138000", sizeof (user.phone));
    g_strlcpy (user.password_hash, "test:hash", sizeof (user.password_hash));
    g_strlcpy (user.username, "测试用户", sizeof (user.username));
    user.created_at = time (NULL);
    user.vehicle_count = 0;
    db_append_user (&user);
}

/* ── Helper: create a test vehicle ──────────────────────────── */

static void
seed_test_vehicle (void)
{
    Vehicle v;
    memset (&v, 0, sizeof (Vehicle));
    g_strlcpy (v.plate_number, "京A12345", sizeof (v.plate_number));
    g_strlcpy (v.brand, "比亚迪", sizeof (v.brand));
    g_strlcpy (v.model, "汉EV", sizeof (v.model));
    g_strlcpy (v.owner_phone, "13800138000", sizeof (v.owner_phone));
    v.battery_capacity = 76.9;
    v.battery_level = 60.0;
    v.battery_percent = 78.0;
    v.efficiency = 15.0;
    v.is_current = TRUE;
    db_append_vehicle (&v);
}

/* ── Init tests ─────────────────────────────────────────────── */

static void
test_db_init_creates_files (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    g_autofree char *users_path = g_build_filename (test_dir, "users.csv", NULL);
    g_autofree char *vehicles_path = g_build_filename (test_dir, "vehicles.csv", NULL);

    g_assert_true (g_file_test (users_path, G_FILE_TEST_EXISTS));
    g_assert_true (g_file_test (vehicles_path, G_FILE_TEST_EXISTS));
}

static void
test_db_init_no_overwrite (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    g_assert_true (db_init ());
}

/* ── User CRUD tests ────────────────────────────────────────── */

static void
test_db_append_user (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    User user;
    memset (&user, 0, sizeof (User));
    g_strlcpy (user.phone, "13800138000", sizeof (user.phone));
    g_strlcpy (user.password_hash, "test:hash", sizeof (user.password_hash));
    g_strlcpy (user.username, "测试用户", sizeof (user.username));
    user.created_at = time (NULL);
    user.vehicle_count = 0;

    g_assert_true (db_append_user (&user));
}

static void
test_db_find_user_exists (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_user ();

    User *found = db_find_user_by_phone ("13800138000");
    g_assert_nonnull (found);
    g_assert_cmpstr (found->username, ==, "测试用户");
    g_free (found);
}

static void
test_db_find_user_not_found (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    User *found = db_find_user_by_phone ("99999999999");
    g_assert_null (found);
}

static void
test_db_read_users (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_user ();

    GPtrArray *users = NULL;
    g_assert_true (db_read_users (&users));
    g_assert_nonnull (users);
    g_assert_cmpint (users->len, >=, 1);
    g_ptr_array_free (users, TRUE);
}

static void
test_db_update_user (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_user ();

    User *user = db_find_user_by_phone ("13800138000");
    g_assert_nonnull (user);

    g_strlcpy (user->username, "更新后的用户", sizeof (user->username));
    g_assert_true (db_update_user (user));
    g_free (user);

    User *updated = db_find_user_by_phone ("13800138000");
    g_assert_nonnull (updated);
    g_assert_cmpstr (updated->username, ==, "更新后的用户");
    g_free (updated);
}

/* ── Vehicle CRUD tests ─────────────────────────────────────── */

static void
test_db_append_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    Vehicle v;
    memset (&v, 0, sizeof (Vehicle));
    g_strlcpy (v.plate_number, "京A12345", sizeof (v.plate_number));
    g_strlcpy (v.brand, "比亚迪", sizeof (v.brand));
    g_strlcpy (v.model, "汉EV", sizeof (v.model));
    g_strlcpy (v.owner_phone, "13800138000", sizeof (v.owner_phone));
    v.battery_capacity = 76.9;
    v.battery_level = 60.0;
    v.battery_percent = 78.0;
    v.efficiency = 15.0;
    v.is_current = TRUE;

    g_assert_true (db_append_vehicle (&v));
}

static void
test_db_find_vehicle_by_plate (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_vehicle ();

    Vehicle *v = db_find_vehicle_by_plate ("京A12345");
    g_assert_nonnull (v);
    g_assert_cmpstr (v->brand, ==, "比亚迪");
    g_assert_cmpfloat (v->battery_capacity, ==, 76.9);
    g_free (v);
}

static void
test_db_find_vehicle_not_found (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    Vehicle *v = db_find_vehicle_by_plate ("不存在的车牌");
    g_assert_null (v);
}

static void
test_db_find_vehicles_by_owner (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_vehicle ();

    GPtrArray *vehicles = db_find_vehicles_by_owner ("13800138000");
    g_assert_nonnull (vehicles);
    g_assert_cmpint (vehicles->len, >=, 1);

    Vehicle *v = g_ptr_array_index (vehicles, 0);
    g_assert_cmpstr (v->plate_number, ==, "京A12345");

    g_ptr_array_free (vehicles, TRUE);
}

static void
test_db_update_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    seed_test_vehicle ();

    Vehicle *v = db_find_vehicle_by_plate ("京A12345");
    g_assert_nonnull (v);

    v->battery_percent = 90.0;
    v->is_current = FALSE;
    g_assert_true (db_update_vehicle (v));
    g_free (v);

    Vehicle *updated = db_find_vehicle_by_plate ("京A12345");
    g_assert_nonnull (updated);
    g_assert_cmpfloat (updated->battery_percent, ==, 90.0);
    g_assert_false (updated->is_current);
    g_free (updated);
}

static void
test_db_remove_vehicle (void *fixture, const void *test_data)
{
    (void) fixture;
    (void) test_data;

    Vehicle v;
    memset (&v, 0, sizeof (Vehicle));
    g_strlcpy (v.plate_number, "京B67890", sizeof (v.plate_number));
    g_strlcpy (v.owner_phone, "13800138000", sizeof (v.owner_phone));
    db_append_vehicle (&v);

    g_assert_true (db_remove_vehicle ("京B67890"));

    Vehicle *found = db_find_vehicle_by_plate ("京B67890");
    g_assert_null (found);
}

/* ── Main ───────────────────────────────────────────────────── */

int
main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);

    g_test_add ("/db/init/creates_files",  void, NULL, test_db_setup, test_db_init_creates_files, test_db_teardown);
    g_test_add ("/db/init/no_overwrite",   void, NULL, test_db_setup, test_db_init_no_overwrite, test_db_teardown);
    g_test_add ("/db/user/append",         void, NULL, test_db_setup, test_db_append_user, test_db_teardown);
    g_test_add ("/db/user/find_exists",    void, NULL, test_db_setup, test_db_find_user_exists, test_db_teardown);
    g_test_add ("/db/user/find_not_found", void, NULL, test_db_setup, test_db_find_user_not_found, test_db_teardown);
    g_test_add ("/db/user/read_all",       void, NULL, test_db_setup, test_db_read_users, test_db_teardown);
    g_test_add ("/db/user/update",         void, NULL, test_db_setup, test_db_update_user, test_db_teardown);
    g_test_add ("/db/vehicle/append",      void, NULL, test_db_setup, test_db_append_vehicle, test_db_teardown);
    g_test_add ("/db/vehicle/find_by_plate", void, NULL, test_db_setup, test_db_find_vehicle_by_plate, test_db_teardown);
    g_test_add ("/db/vehicle/find_not_found", void, NULL, test_db_setup, test_db_find_vehicle_not_found, test_db_teardown);
    g_test_add ("/db/vehicle/find_by_owner", void, NULL, test_db_setup, test_db_find_vehicles_by_owner, test_db_teardown);
    g_test_add ("/db/vehicle/update",      void, NULL, test_db_setup, test_db_update_vehicle, test_db_teardown);
    g_test_add ("/db/vehicle/remove",      void, NULL, test_db_setup, test_db_remove_vehicle, test_db_teardown);

    return g_test_run ();
}