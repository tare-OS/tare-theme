/* test-command.c: the command, run as a person would run it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cairo.h>
#include <glib.h>
#include <glib/gstdio.h>

static gchar *folder;

static gchar *
in_folder (const gchar *name)
{
	return g_build_filename (folder, name, NULL);
}

/* Runs the command with the test's shades, and gives what it said and how it ended. */
static gboolean
run (gchar **said, gchar **complained, ...)
{
	g_autoptr(GPtrArray) argv = g_ptr_array_new ();
	g_autofree gchar *shades = in_folder ("shades");
	g_autoptr(GError) error = NULL;
	gint status = 0;
	const gchar *word;
	va_list words;

	g_ptr_array_add (argv, (gpointer) g_getenv ("TARE_ICONS"));
	g_ptr_array_add (argv, (gpointer) "--shades");
	g_ptr_array_add (argv, shades);
	va_start (words, complained);
	while ((word = va_arg (words, const gchar *)) != NULL)
		g_ptr_array_add (argv, (gpointer) word);
	va_end (words);
	g_ptr_array_add (argv, NULL);

	g_spawn_sync (NULL, (gchar **) argv->pdata, NULL, G_SPAWN_DEFAULT, NULL, NULL, said, complained, &status,
		      &error);
	g_assert_no_error (error);
	return g_spawn_check_wait_status (status, NULL);
}

static void
test_draw (void)
{
	g_autofree gchar *source = in_folder ("sign.svg");
	g_autofree gchar *made = in_folder ("sign.png");
	g_autofree gchar *said = NULL;
	g_autofree gchar *complained = NULL;
	cairo_surface_t *surface;
	const guint32 *row;

	g_assert_true (g_file_set_contents (source,
		"<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64'>"
		"<rect x='4' y='4' width='56' height='56' fill='#e01b24'/>"
		"<rect x='24' y='24' width='16' height='16' fill='#ffffff'/></svg>", -1, NULL));

	g_assert_true (run (&said, &complained, "--accent", "blue", "--draw", source, made, NULL));
	g_assert_cmpstr (complained, ==, "");
	g_assert_nonnull (strstr (said, "accent: the grey that stands out"));

	/* The sign in the middle is in the accent asked for, give or take the shadow's rounding. */
	surface = cairo_image_surface_create_from_png (made);
	g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
	g_assert_cmpint (cairo_image_surface_get_width (surface), ==, 256);
	row = (const guint32 *) (gpointer) (cairo_image_surface_get_data (surface) +
					    128 * cairo_image_surface_get_stride (surface));
	g_assert_cmpint (ABS ((gint) (row[128] >> 16 & 0xff) - 0x35), <=, 1);
	g_assert_cmpint (ABS ((gint) (row[128] >> 8 & 0xff) - 0x84), <=, 1);
	g_assert_cmpint (ABS ((gint) (row[128] & 0xff) - 0xe4), <=, 1);
	cairo_surface_destroy (surface);
}

static void
test_draw_fails (void)
{
	g_autofree gchar *source = in_folder ("words.svg");
	g_autofree gchar *made = in_folder ("words.png");
	g_autofree gchar *said = NULL;
	g_autofree gchar *complained = NULL;

	g_assert_true (g_file_set_contents (source, "these are words\n", -1, NULL));
	g_assert_false (run (&said, &complained, "--accent", "blue", "--draw", source, made, NULL));
	g_assert_nonnull (strstr (complained, "words.svg"));
	g_assert_false (g_file_test (made, G_FILE_TEST_EXISTS));
}

static void
test_unknown_accent (void)
{
	g_autofree gchar *source = in_folder ("sign.svg");
	g_autofree gchar *made = in_folder ("mauve.png");
	g_autofree gchar *said = NULL;
	g_autofree gchar *complained = NULL;

	g_assert_false (run (&said, &complained, "--accent", "mauve", "--draw", source, made, NULL));
	g_assert_nonnull (strstr (complained, "mauve"));
	g_assert_false (g_file_test (made, G_FILE_TEST_EXISTS));
}

/* It keeps the icons of installed apps and draws one when asked to. Told neither, it stays no longer than
 * it takes to say so. */
static void
test_nothing_asked (void)
{
	g_autofree gchar *said = NULL;
	g_autofree gchar *complained = NULL;

	g_assert_false (run (&said, &complained, NULL));
	g_assert_nonnull (strstr (complained, "use --sync"));
	g_assert_cmpstr (said, ==, "");
}

int
main (int argc, char **argv)
{
	g_autoptr(GError) error = NULL;
	g_autofree gchar *shades = NULL;
	int result;

	g_test_init (&argc, &argv, NULL);
	folder = g_dir_make_tmp ("tare-icons-test-XXXXXX", &error);
	g_assert_no_error (error);
	shades = in_folder ("shades");
	g_assert_true (g_file_set_contents (shades,
		"blue #3584e4 #93c0f5 #1b68c6 #438de6 #62a0ea #a4caee #afd4ff #c0d5ea\n"
		"yellow #e5a50a #ffe189 #b98006 #f6bd33 #f8c854 #f5db9d #ffe8a8 #f0dfb5\n", -1, NULL));

	g_test_add_func ("/command/--draw writes one icon in the accent asked for", test_draw);
	g_test_add_func ("/command/--draw says which file is not a picture and writes nothing", test_draw_fails);
	g_test_add_func ("/command/--draw says which accent the theme does not have", test_unknown_accent);
	g_test_add_func ("/command/told nothing, it says how it is used and leaves", test_nothing_asked);
	result = g_test_run ();

	{
		g_autoptr(GDir) dir = g_dir_open (folder, 0, NULL);
		const gchar *name;

		while (dir != NULL && (name = g_dir_read_name (dir)) != NULL) {
			g_autofree gchar *path = g_build_filename (folder, name, NULL);
			g_remove (path);
		}
		g_rmdir (folder);
	}
	return result;
}
