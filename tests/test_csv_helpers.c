#include <glib.h>
#include "../src/models.h"
#include "../src/database.h"

/* ── CSV escape tests ───────────────────────────────────────── */

static void
test_csv_escape_plain (void)
{
    g_autofree char *result = csv_escape_field ("hello");
    g_assert_cmpstr (result, ==, "hello");
}

static void
test_csv_escape_with_comma (void)
{
    g_autofree char *result = csv_escape_field ("hello,world");
    g_assert_cmpstr (result, ==, "\"hello,world\"");
}

static void
test_csv_escape_with_quote (void)
{
    g_autofree char *result = csv_escape_field ("he\"llo");
    g_assert_cmpstr (result, ==, "\"he\"\"llo\"");
}

static void
test_csv_escape_null (void)
{
    g_autofree char *result = csv_escape_field (NULL);
    g_assert_cmpstr (result, ==, "");
}

static void
test_csv_escape_empty (void)
{
    g_autofree char *result = csv_escape_field ("");
    g_assert_cmpstr (result, ==, "");
}

/* ── CSV unescape tests ─────────────────────────────────────── */

static void
test_csv_unescape_plain (void)
{
    g_autofree char *result = csv_unescape_field ("hello");
    g_assert_cmpstr (result, ==, "hello");
}

static void
test_csv_unescape_quoted (void)
{
    g_autofree char *result = csv_unescape_field ("\"hello,world\"");
    g_assert_cmpstr (result, ==, "hello,world");
}

static void
test_csv_unescape_escaped_quote (void)
{
    g_autofree char *result = csv_unescape_field ("\"he\"\"llo\"");
    g_assert_cmpstr (result, ==, "he\"llo");
}

static void
test_csv_unescape_null (void)
{
    g_autofree char *result = csv_unescape_field (NULL);
    g_assert_cmpstr (result, ==, "");
}

/* ── CSV round-trip test ────────────────────────────────────── */

static void
test_csv_escape_roundtrip (void)
{
    const char *original = "hello, \"world\"";
    g_autofree char *escaped = csv_escape_field (original);
    g_autofree char *unescaped = csv_unescape_field (escaped);
    g_assert_cmpstr (unescaped, ==, original);
}

/* ── CSV parse line tests ───────────────────────────────────── */

static void
test_csv_parse_simple (void)
{
    g_auto(GStrv) fields = csv_parse_line ("a,b,c", 3);
    g_assert_nonnull (fields);
    g_assert_cmpstr (fields[0], ==, "a");
    g_assert_cmpstr (fields[1], ==, "b");
    g_assert_cmpstr (fields[2], ==, "c");
    g_assert_null (fields[3]);
}

static void
test_csv_parse_quoted_comma (void)
{
    g_auto(GStrv) fields = csv_parse_line ("\"hello,world\",b", 2);
    g_assert_nonnull (fields);
    g_assert_cmpstr (fields[0], ==, "hello,world");
    g_assert_cmpstr (fields[1], ==, "b");
}

static void
test_csv_parse_empty_line (void)
{
    g_auto(GStrv) fields = csv_parse_line ("", 3);
    g_assert_null (fields);
}

static void
test_csv_parse_null (void)
{
    g_auto(GStrv) fields = csv_parse_line (NULL, 3);
    g_assert_null (fields);
}

static void
test_csv_parse_fewer_fields (void)
{
    g_auto(GStrv) fields = csv_parse_line ("a,b", 4);
    g_assert_nonnull (fields);
    g_assert_cmpstr (fields[0], ==, "a");
    g_assert_cmpstr (fields[1], ==, "b");
    g_assert_cmpstr (fields[2], ==, "");
    g_assert_cmpstr (fields[3], ==, "");
}

/* ── CSV format line tests ──────────────────────────────────── */

static void
test_csv_format_simple (void)
{
    char *fields[] = { "a", "b", "c", NULL };
    g_autofree char *result = csv_format_line (fields);
    g_assert_cmpstr (result, ==, "a,b,c");
}

static void
test_csv_format_with_comma (void)
{
    char *fields[] = { "hello,world", "b", NULL };
    g_autofree char *result = csv_format_line (fields);
    g_assert_cmpstr (result, ==, "\"hello,world\",b");
}

/* ── validate_phone tests ───────────────────────────────────── */

static void
test_validate_phone_valid (void)
{
    g_assert_true (validate_phone ("13800138000"));
}

static void
test_validate_phone_short (void)
{
    g_assert_false (validate_phone ("1380013800"));
}

static void
test_validate_phone_long (void)
{
    g_assert_false (validate_phone ("138001380001"));
}

static void
test_validate_phone_letters (void)
{
    g_assert_false (validate_phone ("1380013800a"));
}

static void
test_validate_phone_null (void)
{
    g_assert_false (validate_phone (NULL));
}

/* ── validate_password tests ────────────────────────────────── */

static void
test_validate_password_valid (void)
{
    g_assert_true (validate_password ("123456"));
}

static void
test_validate_password_short (void)
{
    g_assert_false (validate_password ("12345"));
}

static void
test_validate_password_null (void)
{
    g_assert_false (validate_password (NULL));
}

/* ── generate_verification_code tests ───────────────────────── */

static void
test_generate_verification_code_length (void)
{
    g_autofree char *code = generate_verification_code ();
    g_assert_cmpint (strlen (code), ==, 6);
}

static void
test_generate_verification_code_digits (void)
{
    g_autofree char *code = generate_verification_code ();
    for (int i = 0; i < 6; i++)
        g_assert_true (g_ascii_isdigit (code[i]));
}

/* ── Main ───────────────────────────────────────────────────── */

int
main (int argc, char *argv[])
{
    g_test_init (&argc, &argv, NULL);

    /* CSV escape */
    g_test_add_func ("/csv/escape/plain",        test_csv_escape_plain);
    g_test_add_func ("/csv/escape/with_comma",   test_csv_escape_with_comma);
    g_test_add_func ("/csv/escape/with_quote",   test_csv_escape_with_quote);
    g_test_add_func ("/csv/escape/null",         test_csv_escape_null);
    g_test_add_func ("/csv/escape/empty",        test_csv_escape_empty);

    /* CSV unescape */
    g_test_add_func ("/csv/unescape/plain",       test_csv_unescape_plain);
    g_test_add_func ("/csv/unescape/quoted",      test_csv_unescape_quoted);
    g_test_add_func ("/csv/unescape/escaped_quote", test_csv_unescape_escaped_quote);
    g_test_add_func ("/csv/unescape/null",        test_csv_unescape_null);

    /* CSV round-trip */
    g_test_add_func ("/csv/escape/roundtrip",    test_csv_escape_roundtrip);

    /* CSV parse */
    g_test_add_func ("/csv/parse/simple",        test_csv_parse_simple);
    g_test_add_func ("/csv/parse/quoted_comma",  test_csv_parse_quoted_comma);
    g_test_add_func ("/csv/parse/empty",         test_csv_parse_empty_line);
    g_test_add_func ("/csv/parse/null",          test_csv_parse_null);
    g_test_add_func ("/csv/parse/fewer_fields",  test_csv_parse_fewer_fields);

    /* CSV format */
    g_test_add_func ("/csv/format/simple",       test_csv_format_simple);
    g_test_add_func ("/csv/format/with_comma",   test_csv_format_with_comma);

    /* validate_phone */
    g_test_add_func ("/validate/phone/valid",    test_validate_phone_valid);
    g_test_add_func ("/validate/phone/short",    test_validate_phone_short);
    g_test_add_func ("/validate/phone/long",     test_validate_phone_long);
    g_test_add_func ("/validate/phone/letters",  test_validate_phone_letters);
    g_test_add_func ("/validate/phone/null",     test_validate_phone_null);

    /* validate_password */
    g_test_add_func ("/validate/password/valid", test_validate_password_valid);
    g_test_add_func ("/validate/password/short", test_validate_password_short);
    g_test_add_func ("/validate/password/null",  test_validate_password_null);

    /* generate_verification_code */
    g_test_add_func ("/generate/code/length",    test_generate_verification_code_length);
    g_test_add_func ("/generate/code/digits",    test_generate_verification_code_digits);

    return g_test_run ();
}