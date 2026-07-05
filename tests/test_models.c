#include <glib.h>
#include "../src/models.h"

/* ── User model tests ───────────────────────────────────────── */

static void
test_user_create_destroy (void)
{
    User *u = g_new0 (User, 1);
    g_assert_nonnull (u);
    g_assert_cmpint (u->vehicle_count, ==, 0);
    g_assert_cmpint (u->created_at, ==, 0);
    g_free (u);
}

static void
test_user_deep_copy (void)
{
    User *u1 = g_new0 (User, 1);
    g_strlcpy (u1->phone, "13800138000", sizeof (u1->phone));
    g_strlcpy (u1->username, "测试用户", sizeof (u1->username));

    User *u2 = g_memdup2 (u1, sizeof (User));
    g_assert_cmpstr (u2->phone, ==, "13800138000");
    g_assert_cmpstr (u2->username, ==, "测试用户");

    /* Modify original, copy should be unaffected */
    g_strlcpy (u1->phone, "13900139000", sizeof (u1->phone));
    g_assert_cmpstr (u2->phone, ==, "13800138000");

    g_free (u1);
    g_free (u2);
}

/* ── Vehicle model tests ────────────────────────────────────── */

static void
test_vehicle_create_destroy (void)
{
    Vehicle *v = g_new0 (Vehicle, 1);
    g_assert_nonnull (v);
    g_assert_cmpfloat (v->battery_capacity, ==, 0.0);
    g_assert_false (v->is_current);
    g_free (v);
}

static void
test_vehicle_deep_copy (void)
{
    Vehicle *v1 = g_new0 (Vehicle, 1);
    g_strlcpy (v1->plate_number, "京A12345", sizeof (v1->plate_number));
    v1->battery_capacity = 76.9;
    v1->battery_percent = 80.0;
    v1->is_current = TRUE;

    Vehicle *v2 = g_memdup2 (v1, sizeof (Vehicle));
    g_assert_cmpstr (v2->plate_number, ==, "京A12345");
    g_assert_cmpfloat (v2->battery_capacity, ==, 76.9);
    g_assert_true (v2->is_current);

    g_free (v1);
    g_free (v2);
}

/* ── ChargingStation model test ─────────────────────────────── */

static void
test_station_create (void)
{
    ChargingStation *s = g_new0 (ChargingStation, 1);
    g_assert_nonnull (s);
    g_assert_cmpint (s->type, ==, 0);
    g_free (s);
}

/* ── ChargingRecord model test ──────────────────────────────── */

static void
test_record_create (void)
{
    ChargingRecord *r = g_new0 (ChargingRecord, 1);
    g_assert_nonnull (r);
    g_assert_cmpint (r->record_id, ==, 0);
    g_free (r);
}

/* ── RoutePlan model test ───────────────────────────────────── */

static void
test_route_plan_create (void)
{
    RoutePlan *p = g_new0 (RoutePlan, 1);
    g_assert_nonnull (p);
    g_assert_cmpint (p->need_charge, ==, 0);
    g_assert_null (p->stations);
    g_free (p);
}

/* ── Main ───────────────────────────────────────────────────── */

int
main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);

    g_test_add_func ("/models/user/create_destroy", test_user_create_destroy);
    g_test_add_func ("/models/user/deep_copy",      test_user_deep_copy);
    g_test_add_func ("/models/vehicle/create_destroy", test_vehicle_create_destroy);
    g_test_add_func ("/models/vehicle/deep_copy",      test_vehicle_deep_copy);
    g_test_add_func ("/models/station/create",      test_station_create);
    g_test_add_func ("/models/record/create",        test_record_create);
    g_test_add_func ("/models/route_plan/create",    test_route_plan_create);

    return g_test_run ();
}