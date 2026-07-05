#include "communication.h"
#include "database.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── Password hashing (SHA-256 + salt) ──────────────────────── */

char *
comm_hash_password (const char *password)
{
    /* Generate a random 16-byte salt */
    g_autofree char *salt = g_malloc0 (33);
    GRand *rand = g_rand_new ();
    for (int i = 0; i < 16; i++)
    {
        salt[i] = (char) g_rand_int_range (rand, 0, 256);
    }
    g_rand_free (rand);

    /* Hex-encode the salt */
    g_autofree char *salt_hex = g_malloc0 (33);
    for (int i = 0; i < 16; i++)
    {
        g_snprintf (salt_hex + i * 2, 3, "%02x", (unsigned char) salt[i]);
    }

    /* Compute SHA-256 of (salt + password) */
    g_autofree char *combined = g_strconcat (salt, password, NULL);
    g_autofree char *hash = g_compute_checksum_for_string (G_CHECKSUM_SHA256,
                                                            combined, -1);

    /* Format: "salt_hex:hash" */
    return g_strdup_printf ("%s:%s", salt_hex, hash);
}

gboolean
comm_verify_password (const char *password, const char *stored)
{
    if (stored == NULL || password == NULL)
        return FALSE;

    /* Split "salt_hex:hash" */
    g_autofree char **parts = g_strsplit (stored, ":", 2);
    if (parts[0] == NULL || parts[1] == NULL)
        return FALSE;

    const char *salt_hex = parts[0];
    const char *expected_hash = parts[1];

    /* Convert hex salt back to binary */
    gsize salt_len = strlen (salt_hex) / 2;
    g_autofree char *salt = g_malloc0 (salt_len + 1);
    for (gsize i = 0; i < salt_len; i++)
    {
        unsigned int byte;
        sscanf (salt_hex + i * 2, "%02x", &byte);
        salt[i] = (char) byte;
    }

    /* Compute SHA-256 of (salt + password) */
    g_autofree char *combined = g_strconcat (salt, password, NULL);
    g_autofree char *computed_hash = g_compute_checksum_for_string (
        G_CHECKSUM_SHA256, combined, -1);

    return g_strcmp0 (computed_hash, expected_hash) == 0;
}

/* ── Phase 1: User & Vehicle operations ─────────────────────── */

User *
comm_user_login (const char *phone, const char *password)
{
    User *user = db_find_user_by_phone (phone);
    if (user == NULL)
        return NULL;

    if (!comm_verify_password (password, user->password_hash))
    {
        g_free (user);
        return NULL;
    }

    return user;
}

gboolean
comm_user_register (const char *phone, const char *password,
                     const char *username)
{
    /* Check if phone already exists */
    User *existing = db_find_user_by_phone (phone);
    if (existing != NULL)
    {
        g_free (existing);
        return FALSE;
    }

    User user;
    memset (&user, 0, sizeof (User));
    g_strlcpy (user.phone, phone, sizeof (user.phone));
    g_strlcpy (user.username, username, sizeof (user.username));

    g_autofree char *hashed = comm_hash_password (password);
    g_strlcpy (user.password_hash, hashed, sizeof (user.password_hash));

    user.created_at = time (NULL);
    user.vehicle_count = 0;

    return db_append_user (&user);
}

gboolean
comm_user_update_password (const char *phone, const char *new_password)
{
    User *user = db_find_user_by_phone (phone);
    if (user == NULL)
        return FALSE;

    g_autofree char *hashed = comm_hash_password (new_password);
    g_strlcpy (user->password_hash, hashed, sizeof (user->password_hash));

    gboolean ret = db_update_user (user);
    g_free (user);
    return ret;
}

GPtrArray *
comm_get_vehicles (const char *phone)
{
    return db_find_vehicles_by_owner (phone);
}

gboolean
comm_add_vehicle (const char *phone, const char *plate)
{
    /* Check if vehicle already exists */
    Vehicle *existing = db_find_vehicle_by_plate (plate);
    if (existing != NULL)
    {
        /* Vehicle exists, update owner if needed */
        if (g_strcmp0 (existing->owner_phone, phone) != 0)
        {
            g_strlcpy (existing->owner_phone, phone,
                       sizeof (existing->owner_phone));
            gboolean ret = db_update_vehicle (existing);
            g_free (existing);
            return ret;
        }
        g_free (existing);
        return FALSE; /* Already bound to this user */
    }

    /* Create new vehicle record */
    Vehicle vehicle;
    memset (&vehicle, 0, sizeof (Vehicle));
    g_strlcpy (vehicle.plate_number, plate, sizeof (vehicle.plate_number));
    g_strlcpy (vehicle.owner_phone, phone, sizeof (vehicle.owner_phone));
    g_strlcpy (vehicle.brand, "未知", sizeof (vehicle.brand));
    g_strlcpy (vehicle.model, "未知", sizeof (vehicle.model));
    vehicle.battery_capacity = 60.0;
    vehicle.battery_level    = 60.0;
    vehicle.battery_percent  = 100.0;
    vehicle.efficiency       = 15.0;
    vehicle.is_current       = FALSE;

    return db_append_vehicle (&vehicle);
}

gboolean
comm_remove_vehicle (const char *plate)
{
    return db_remove_vehicle (plate);
}

Vehicle *
comm_get_vehicle_info (const char *plate)
{
    return db_find_vehicle_by_plate (plate);
}

gboolean
comm_set_current_vehicle (const char *plate, const char *phone)
{
    /* Unset all current vehicles for this owner */
    GPtrArray *vehicles = db_find_vehicles_by_owner (phone);

    for (guint i = 0; i < vehicles->len; i++)
    {
        Vehicle *v = g_ptr_array_index (vehicles, i);
        if (v->is_current)
        {
            v->is_current = FALSE;
            db_update_vehicle (v);
        }
    }

    /* Set the target vehicle as current */
    Vehicle *target = db_find_vehicle_by_plate (plate);
    if (target == NULL)
    {
        g_ptr_array_free (vehicles, TRUE);
        return FALSE;
    }

    target->is_current = TRUE;
    gboolean ret = db_update_vehicle (target);

    g_free (target);
    g_ptr_array_free (vehicles, TRUE);
    return ret;
}

/* ── Phase 2 stub implementations ───────────────────────────── */

RoutePlan *
comm_plan_route (const char *origin, const char *dest)
{
    /* Phase 1: not implemented */
    (void) origin;
    (void) dest;
    return NULL;
}

GPtrArray *
comm_query_stations_nearby (double lon, double lat, double radius)
{
    /* Phase 1: return empty array */
    (void) lon;
    (void) lat;
    (void) radius;
    return g_ptr_array_new ();
}

GPtrArray *
comm_query_stations_along_route (RoutePlan *plan)
{
    /* Phase 1: return empty array */
    (void) plan;
    return g_ptr_array_new ();
}

gboolean
comm_get_battery_status (const char *plate, Vehicle **out_vehicle)
{
    /* Phase 1: read from CSV */
    if (out_vehicle == NULL)
        return FALSE;

    *out_vehicle = db_find_vehicle_by_plate (plate);
    return (*out_vehicle != NULL);
}

gboolean
comm_save_charging_record (ChargingRecord *rec)
{
    /* Phase 1: not implemented */
    (void) rec;
    return FALSE;
}

GPtrArray *
comm_get_charging_history (const char *plate)
{
    /* Phase 1: return empty array */
    (void) plate;
    return g_ptr_array_new ();
}