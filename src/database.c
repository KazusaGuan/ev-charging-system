#include "database.h"

#include <string.h>
#include <stdlib.h>

/* ── Internal state ─────────────────────────────────────────── */

static char *g_data_dir = NULL;

/* ── CSV header templates ───────────────────────────────────── */

static const char *USER_CSV_HEADER =
    "phone,password_hash,username,id_number,created_at,vehicle_count\n";

static const char *VEHICLE_CSV_HEADER =
    "vin,plate_number,brand,model,battery_capacity,battery_level,"
    "battery_percent,odometer,efficiency,owner_phone,is_current\n";

/* ── Helper: build full path ────────────────────────────────── */

static char *
build_path (const char *filename)
{
    const char *dir = g_data_dir ? g_data_dir : "data";
    return g_build_filename (dir, filename, NULL);
}

/* ── Helper: ensure file exists with header ─────────────────── */

static gboolean
ensure_file (const char *filename, const char *header)
{
    g_autofree char *path = build_path (filename);

    if (g_file_test (path, G_FILE_TEST_EXISTS))
        return TRUE;

    /* Ensure parent directory exists */
    g_autofree char *parent = g_path_get_dirname (path);
    if (g_mkdir_with_parents (parent, 0755) != 0)
    {
        g_warning ("Failed to create data directory: %s", parent);
        return FALSE;
    }

    return g_file_set_contents (path, header, -1, NULL);
}

/* ── Public: data dir ───────────────────────────────────────── */

void
db_set_data_dir (const char *dir)
{
    g_free (g_data_dir);
    g_data_dir = g_strdup (dir);
}

const char *
db_get_data_dir (void)
{
    return g_data_dir ? g_data_dir : "data";
}

/* ── Public: init ───────────────────────────────────────────── */

gboolean
db_init (void)
{
    if (!ensure_file ("users.csv", USER_CSV_HEADER))
        return FALSE;

    if (!ensure_file ("vehicles.csv", VEHICLE_CSV_HEADER))
        return FALSE;

    return TRUE;
}

/* ── Internal: generic CSV reader ───────────────────────────── */

static GPtrArray *
read_csv (const char *filename, int field_count,
          void *(*parse_row)(char **fields))
{
    g_autofree char *path = build_path (filename);
    char *contents = NULL;
    gsize length = 0;

    if (!g_file_get_contents (path, &contents, &length, NULL))
        return NULL;

    GPtrArray *list = g_ptr_array_new_with_free_func (g_free);

    g_autofree char **lines = g_strsplit (contents, "\n", -1);
    g_free (contents);

    /* Skip header line (line 0), parse from line 1 */
    for (int i = 1; lines[i] != NULL; i++)
    {
        if (lines[i][0] == '\0')
            continue;

        g_autofree char **fields = csv_parse_line (lines[i], field_count);
        if (fields == NULL)
            continue;

        void *item = parse_row (fields);
        if (item != NULL)
            g_ptr_array_add (list, item);
    }

    return list;
}

/* ── Internal: generic CSV writer ───────────────────────────── */

static gboolean
write_csv (const char *filename, const char *header,
           GPtrArray *items, char *(*format_row)(gpointer))
{
    g_autofree char *path = build_path (filename);
    GString *content = g_string_new (header);

    for (guint i = 0; i < items->len; i++)
    {
        g_autofree char *row = format_row (g_ptr_array_index (items, i));
        g_string_append (content, row);
        g_string_append_c (content, '\n');
    }

    gboolean ret = g_file_set_contents (path, content->str, (gssize) content->len, NULL);
    g_string_free (content, TRUE);
    return ret;
}

/* ── User parse / format helpers ────────────────────────────── */

static void *
parse_user_row (char **fields)
{
    User *u = g_new0 (User, 1);
    g_strlcpy (u->phone,         fields[0], sizeof (u->phone));
    g_strlcpy (u->password_hash, fields[1], sizeof (u->password_hash));
    g_strlcpy (u->username,      fields[2], sizeof (u->username));
    g_strlcpy (u->id_number,     fields[3], sizeof (u->id_number));
    u->created_at    = (time_t) g_ascii_strtoll (fields[4], NULL, 10);
    u->vehicle_count = (int) g_ascii_strtoll (fields[5], NULL, 10);
    return u;
}

static char *
format_user_row (gpointer data)
{
    User *u = (User *) data;
    return g_strdup_printf ("%s,%s,%s,%s,%ld,%d",
        u->phone, u->password_hash, u->username, u->id_number,
        (long) u->created_at, u->vehicle_count);
}

/* ── Vehicle parse / format helpers ─────────────────────────── */

static void *
parse_vehicle_row (char **fields)
{
    Vehicle *v = g_new0 (Vehicle, 1);
    g_strlcpy (v->vin,          fields[0],  sizeof (v->vin));
    g_strlcpy (v->plate_number, fields[1],  sizeof (v->plate_number));
    g_strlcpy (v->brand,        fields[2],  sizeof (v->brand));
    g_strlcpy (v->model,        fields[3],  sizeof (v->model));
    v->battery_capacity = g_ascii_strtod (fields[4],  NULL);
    v->battery_level    = g_ascii_strtod (fields[5],  NULL);
    v->battery_percent  = g_ascii_strtod (fields[6],  NULL);
    v->odometer         = g_ascii_strtod (fields[7],  NULL);
    v->efficiency       = g_ascii_strtod (fields[8],  NULL);
    g_strlcpy (v->owner_phone,  fields[9],  sizeof (v->owner_phone));
    v->is_current       = (gboolean) g_ascii_strtoll (fields[10], NULL, 10);
    return v;
}

static char *
format_vehicle_row (gpointer data)
{
    Vehicle *v = (Vehicle *) data;
    return g_strdup_printf ("%s,%s,%s,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%s,%d",
        v->vin, v->plate_number, v->brand, v->model,
        v->battery_capacity, v->battery_level, v->battery_percent,
        v->odometer, v->efficiency, v->owner_phone,
        v->is_current ? 1 : 0);
}

/* ── User CRUD implementations ──────────────────────────────── */

gboolean
db_read_users (GPtrArray **out_users)
{
    GPtrArray *list = read_csv ("users.csv", USER_FIELD_COUNT, parse_user_row);
    if (list == NULL)
        return FALSE;

    *out_users = list;
    return TRUE;
}

gboolean
db_write_users (GPtrArray *users)
{
    return write_csv ("users.csv", USER_CSV_HEADER, users, format_user_row);
}

User *
db_find_user_by_phone (const char *phone)
{
    GPtrArray *users = NULL;
    if (!db_read_users (&users))
        return NULL;

    User *found = NULL;
    for (guint i = 0; i < users->len; i++)
    {
        User *u = g_ptr_array_index (users, i);
        if (g_strcmp0 (u->phone, phone) == 0)
        {
            /* Return a copy so caller can own it */
            found = g_memdup2 (u, sizeof (User));
            break;
        }
    }

    /* Free all users except the found one */
    g_ptr_array_free (users, TRUE);
    return found;
}

gboolean
db_append_user (User *user)
{
    g_autofree char *path = build_path ("users.csv");
    g_autofree char *row = format_user_row (user);

    char *contents = NULL;
    gsize length = 0;

    if (!g_file_get_contents (path, &contents, &length, NULL))
        return FALSE;

    /* Append new row */
    GString *new_content = g_string_new (contents);
    g_string_append (new_content, row);
    g_string_append_c (new_content, '\n');
    g_free (contents);

    gboolean ret = g_file_set_contents (path, new_content->str,
                                         (gssize) new_content->len, NULL);
    g_string_free (new_content, TRUE);
    return ret;
}

gboolean
db_update_user (User *user)
{
    GPtrArray *users = NULL;
    if (!db_read_users (&users))
        return FALSE;

    gboolean found = FALSE;
    for (guint i = 0; i < users->len; i++)
    {
        User *u = g_ptr_array_index (users, i);
        if (g_strcmp0 (u->phone, user->phone) == 0)
        {
            g_free (u);
            users->pdata[i] = g_memdup2 (user, sizeof (User));
            found = TRUE;
            break;
        }
    }

    gboolean ret = found ? db_write_users (users) : FALSE;
    g_ptr_array_free (users, TRUE);
    return ret;
}

/* ── Vehicle CRUD implementations ───────────────────────────── */

gboolean
db_read_vehicles (GPtrArray **out_vehicles)
{
    GPtrArray *list = read_csv ("vehicles.csv", VEHICLE_FIELD_COUNT, parse_vehicle_row);
    if (list == NULL)
        return FALSE;

    *out_vehicles = list;
    return TRUE;
}

gboolean
db_write_vehicles (GPtrArray *vehicles)
{
    return write_csv ("vehicles.csv", VEHICLE_CSV_HEADER, vehicles, format_vehicle_row);
}

GPtrArray *
db_find_vehicles_by_owner (const char *phone)
{
    GPtrArray *all = NULL;
    if (!db_read_vehicles (&all))
        return g_ptr_array_new_with_free_func (g_free);

    GPtrArray *result = g_ptr_array_new_with_free_func (g_free);
    for (guint i = 0; i < all->len; i++)
    {
        Vehicle *v = g_ptr_array_index (all, i);
        if (g_strcmp0 (v->owner_phone, phone) == 0)
            g_ptr_array_add (result, g_memdup2 (v, sizeof (Vehicle)));
    }

    g_ptr_array_free (all, TRUE);
    return result;
}

Vehicle *
db_find_vehicle_by_plate (const char *plate)
{
    GPtrArray *all = NULL;
    if (!db_read_vehicles (&all))
        return NULL;

    Vehicle *found = NULL;
    for (guint i = 0; i < all->len; i++)
    {
        Vehicle *v = g_ptr_array_index (all, i);
        if (g_strcmp0 (v->plate_number, plate) == 0)
        {
            found = g_memdup2 (v, sizeof (Vehicle));
            break;
        }
    }

    g_ptr_array_free (all, TRUE);
    return found;
}

gboolean
db_append_vehicle (Vehicle *vehicle)
{
    g_autofree char *path = build_path ("vehicles.csv");
    g_autofree char *row = format_vehicle_row (vehicle);

    char *contents = NULL;
    gsize length = 0;

    if (!g_file_get_contents (path, &contents, &length, NULL))
        return FALSE;

    GString *new_content = g_string_new (contents);
    g_string_append (new_content, row);
    g_string_append_c (new_content, '\n');
    g_free (contents);

    gboolean ret = g_file_set_contents (path, new_content->str,
                                         (gssize) new_content->len, NULL);
    g_string_free (new_content, TRUE);
    return ret;
}

gboolean
db_remove_vehicle (const char *plate)
{
    GPtrArray *vehicles = NULL;
    if (!db_read_vehicles (&vehicles))
        return FALSE;

    gboolean found = FALSE;
    for (guint i = 0; i < vehicles->len; i++)
    {
        Vehicle *v = g_ptr_array_index (vehicles, i);
        if (g_strcmp0 (v->plate_number, plate) == 0)
        {
            g_ptr_array_remove_index (vehicles, i);
            found = TRUE;
            break;
        }
    }

    gboolean ret = found ? db_write_vehicles (vehicles) : FALSE;
    g_ptr_array_free (vehicles, TRUE);
    return ret;
}

/* ── CSV utility functions ──────────────────────────────────── */

char *
csv_escape_field (const char *field)
{
    if (field == NULL)
        return g_strdup ("");

    /* Check if escaping is needed */
    gboolean needs_escape = FALSE;
    for (const char *p = field; *p != '\0'; p++)
    {
        if (*p == CSV_DELIMITER || *p == CSV_QUOTE || *p == '\n' || *p == '\r')
        {
            needs_escape = TRUE;
            break;
        }
    }

    if (!needs_escape)
        return g_strdup (field);

    /* Escape: wrap in double quotes, double internal quotes */
    GString *escaped = g_string_new ("\"");
    for (const char *p = field; *p != '\0'; p++)
    {
        if (*p == CSV_QUOTE)
            g_string_append_c (escaped, CSV_QUOTE);
        g_string_append_c (escaped, *p);
    }
    g_string_append_c (escaped, '"');

    return g_string_free (escaped, FALSE);
}

char *
csv_unescape_field (const char *field)
{
    if (field == NULL)
        return g_strdup ("");

    gsize len = strlen (field);

    /* Check if field is quoted */
    if (len < 2 || field[0] != CSV_QUOTE || field[len - 1] != CSV_QUOTE)
        return g_strdup (field);

    /* Unescape: remove surrounding quotes, un-double internal quotes */
    GString *unescaped = g_string_new ("");
    for (gsize i = 1; i < len - 1; i++)
    {
        if (field[i] == CSV_QUOTE && field[i + 1] == CSV_QUOTE)
        {
            g_string_append_c (unescaped, CSV_QUOTE);
            i++; /* Skip the doubled quote */
        }
        else
        {
            g_string_append_c (unescaped, field[i]);
        }
    }

    return g_string_free (unescaped, FALSE);
}

char **
csv_parse_line (const char *line, int field_count)
{
    if (line == NULL || line[0] == '\0')
        return NULL;

    char **fields = g_new0 (char *, field_count + 1);
    int idx = 0;
    const char *p = line;

    while (*p != '\0' && idx < field_count)
    {
        /* Skip leading whitespace */
        while (*p == ' ' || *p == '\t')
            p++;

        if (*p == CSV_QUOTE)
        {
            /* Quoted field */
            p++; /* Skip opening quote */
            GString *field = g_string_new ("");
            while (*p != '\0')
            {
                if (*p == CSV_QUOTE)
                {
                    if (*(p + 1) == CSV_QUOTE)
                    {
                        /* Escaped quote */
                        g_string_append_c (field, CSV_QUOTE);
                        p += 2;
                    }
                    else
                    {
                        /* End of quoted field */
                        p++;
                        break;
                    }
                }
                else
                {
                    g_string_append_c (field, *p);
                    p++;
                }
            }
            fields[idx++] = g_string_free (field, FALSE);
        }
        else
        {
            /* Unquoted field */
            GString *field = g_string_new ("");
            while (*p != '\0' && *p != CSV_DELIMITER && *p != '\n' && *p != '\r')
            {
                g_string_append_c (field, *p);
                p++;
            }
            /* Trim trailing whitespace */
            while (field->len > 0 && (field->str[field->len - 1] == ' ' ||
                   field->str[field->len - 1] == '\t'))
            {
                g_string_truncate (field, field->len - 1);
            }
            fields[idx++] = g_string_free (field, FALSE);
        }

        /* Skip delimiter */
        if (*p == CSV_DELIMITER)
            p++;
    }

    /* Fill remaining fields with empty strings */
    while (idx < field_count)
    {
        fields[idx++] = g_strdup ("");
    }

    return fields;
}

char *
csv_format_line (char **fields)
{
    if (fields == NULL)
        return g_strdup ("");

    GString *line = g_string_new ("");
    for (int i = 0; fields[i] != NULL; i++)
    {
        if (i > 0)
            g_string_append_c (line, CSV_DELIMITER);

        g_autofree char *escaped = csv_escape_field (fields[i]);
        g_string_append (line, escaped);
    }

    return g_string_free (line, FALSE);
}

/* ── Validation utility functions ───────────────────────────── */

gboolean
validate_phone (const char *phone)
{
    if (phone == NULL)
        return FALSE;

    gsize len = strlen (phone);
    if (len != 11)
        return FALSE;

    for (gsize i = 0; i < len; i++)
    {
        if (!g_ascii_isdigit (phone[i]))
            return FALSE;
    }

    return TRUE;
}

gboolean
validate_password (const char *password)
{
    if (password == NULL)
        return FALSE;

    return strlen (password) >= 6;
}

char *
generate_verification_code (void)
{
    GRand *rand = g_rand_new ();
    char *code = g_strdup_printf ("%06d", g_rand_int_range (rand, 0, 1000000));
    g_rand_free (rand);
    return code;
}

gboolean
db_update_vehicle (Vehicle *vehicle)
{
    GPtrArray *vehicles = NULL;
    if (!db_read_vehicles (&vehicles))
        return FALSE;

    gboolean found = FALSE;
    for (guint i = 0; i < vehicles->len; i++)
    {
        Vehicle *v = g_ptr_array_index (vehicles, i);
        if (g_strcmp0 (v->plate_number, vehicle->plate_number) == 0)
        {
            g_free (v);
            vehicles->pdata[i] = g_memdup2 (vehicle, sizeof (Vehicle));
            found = TRUE;
            break;
        }
    }

    gboolean ret = found ? db_write_vehicles (vehicles) : FALSE;
    g_ptr_array_free (vehicles, TRUE);
    return ret;
}