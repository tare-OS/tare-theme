/* test-sync.c: the command keeping a person's app icons, in a made-up home on a made-up system.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cairo.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <utime.h>

#define SIGN \
	"<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64'>" \
	"<rect x='4' y='4' width='56' height='56' fill='#e01b24'/>" \
	"<rect x='24' y='24' width='16' height='16' fill='#ffffff'/></svg>"

static gchar *world;

static gchar *
in_world (const gchar *path)
{
	return g_build_filename (world, path, NULL);
}

static void
put (const gchar *path, const gchar *text)
{
	g_autofree gchar *file = in_world (path);
	g_autofree gchar *folder = g_path_get_dirname (file);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0755), ==, 0);
	g_assert_true (g_file_set_contents (file, text, -1, NULL));
}

static void
put_launcher (const gchar *name, const gchar *icon)
{
	g_autofree gchar *path = g_strdup_printf ("system/applications/%s.desktop", name);
	g_autofree gchar *text = g_strdup_printf ("[Desktop Entry]\nType=Application\nName=%s\nExec=true\nIcon=%s\n",
						  name, icon);

	put (path, text);
}

static void
put_png (const gchar *path, gint side)
{
	g_autofree gchar *file = in_world (path);
	g_autofree gchar *folder = g_path_get_dirname (file);
	cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, side, side);
	cairo_t *cr = cairo_create (surface);

	cairo_set_source_rgb (cr, 0x33 / 255.0, 0xd1 / 255.0, 0x7a / 255.0);
	cairo_paint (cr);
	cairo_destroy (cr);
	g_assert_cmpint (g_mkdir_with_parents (folder, 0755), ==, 0);
	g_assert_cmpint (cairo_surface_write_to_png (surface, file), ==, CAIRO_STATUS_SUCCESS);
	cairo_surface_destroy (surface);
}

static void
take (const gchar *path)
{
	g_autofree gchar *file = in_world (path);

	g_assert_cmpint (g_remove (file), ==, 0);
}

static gboolean
there (const gchar *path)
{
	g_autofree gchar *file = in_world (path);

	return g_file_test (file, G_FILE_TEST_EXISTS);
}

static gchar *
contents (const gchar *path)
{
	g_autofree gchar *file = in_world (path);
	gchar *text = NULL;

	g_assert_true (g_file_get_contents (file, &text, NULL, NULL));
	return text;
}

/* The moment a file was last written, set far back so that writing it again shows. */
static void
make_old (const gchar *path)
{
	g_autofree gchar *file = in_world (path);
	struct utimbuf old = { 1000000000, 1000000000 };

	g_assert_cmpint (g_utime (file, &old), ==, 0);
}

static gboolean
is_old (const gchar *path)
{
	g_autofree gchar *file = in_world (path);
	GStatBuf buf;

	g_assert_cmpint (g_stat (file, &buf), ==, 0);
	return buf.st_mtime == 1000000000;
}

/* Runs the command in the made-up home. */
static gboolean
run (const gchar *what, gchar **said, gchar **complained)
{
	g_autofree gchar *shades = in_world ("shades");
	g_autofree gchar *home = in_world ("home");
	g_autofree gchar *data = in_world ("home/data");
	g_autofree gchar *state = in_world ("home/state");
	g_autofree gchar *cache = in_world ("home/cache");
	g_autofree gchar *config = in_world ("home/config");
	g_autofree gchar *system = in_world ("system");
	g_auto(GStrv) env = g_get_environ ();
	const gchar *argv[] = { g_getenv ("TARE_ICONS"), "--shades", shades, what, NULL };
	g_autofree gchar *out = NULL;
	g_autofree gchar *err = NULL;
	g_autoptr(GError) error = NULL;
	gint status = 0;

	env = g_environ_setenv (env, "HOME", home, TRUE);
	env = g_environ_setenv (env, "XDG_DATA_HOME", data, TRUE);
	env = g_environ_setenv (env, "XDG_STATE_HOME", state, TRUE);
	env = g_environ_setenv (env, "XDG_CACHE_HOME", cache, TRUE);
	env = g_environ_setenv (env, "XDG_CONFIG_HOME", config, TRUE);
	env = g_environ_setenv (env, "XDG_DATA_DIRS", system, TRUE);
	g_spawn_sync (NULL, (gchar **) argv, env, G_SPAWN_DEFAULT, NULL, NULL, &out, &err, &status, &error);
	g_assert_no_error (error);
	if (said != NULL)
		*said = g_steal_pointer (&out);
	if (complained != NULL)
		*complained = g_steal_pointer (&err);
	return g_spawn_check_wait_status (status, NULL);
}

#define sync() g_assert_true (run ("--sync", NULL, NULL))

/* A world with one app whose icon is an SVG, and a theme with two accents. Each test starts from it. */
static void
begin (void)
{
	g_autoptr(GError) error = NULL;

	world = g_dir_make_tmp ("tare-icons-test-XXXXXX", &error);
	g_assert_no_error (error);
	put ("shades",
	     "blue #3584e4 #93c0f5 #1b68c6 #438de6 #62a0ea #a4caee #afd4ff #c0d5ea\n"
	     "yellow #e5a50a #ffe189 #b98006 #f6bd33 #f8c854 #f5db9d #ffe8a8 #f0dfb5\n");
	put ("system/icons/Tare-blue/index.theme", "[Icon Theme]\nName=Tare-blue\n");
	put ("system/icons/Tare-yellow/index.theme", "[Icon Theme]\nName=Tare-yellow\n");
	put_launcher ("one", "one");
	put ("system/icons/hicolor/scalable/apps/one.svg", SIGN);
}

static void
remove_all (const gchar *path)
{
	g_autoptr(GDir) dir = g_dir_open (path, 0, NULL);
	const gchar *name;

	while (dir != NULL && (name = g_dir_read_name (dir)) != NULL) {
		g_autofree gchar *child = g_build_filename (path, name, NULL);
		remove_all (child);
	}
	g_remove (path);
}

static void
end (void)
{
	remove_all (world);
	g_clear_pointer (&world, g_free);
}

#define BLUE "home/data/icons/Tare-blue/scalable/apps/"
#define YELLOW "home/data/icons/Tare-yellow/scalable/apps/"

static void
test_every_accent (void)
{
	g_autofree gchar *file = NULL;
	cairo_surface_t *surface;
	const guint32 *row;

	begin ();
	sync ();
	g_assert_true (there (BLUE "one.png"));
	g_assert_true (there (YELLOW "one.png"));

	/* Each is in its own accent: the sign in the middle is blue in one and yellow in the other. */
	file = in_world (YELLOW "one.png");
	surface = cairo_image_surface_create_from_png (file);
	g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
	g_assert_cmpint (cairo_image_surface_get_width (surface), ==, 256);
	row = (const guint32 *) (gpointer) (cairo_image_surface_get_data (surface) +
					    128 * cairo_image_surface_get_stride (surface));
	g_assert_cmpint (ABS ((gint) (row[128] >> 16 & 0xff) - 0xe5), <=, 1);
	g_assert_cmpint (ABS ((gint) (row[128] >> 8 & 0xff) - 0xa5), <=, 1);
	/* the shadow's filter rounds a dark channel further than a light one */
	g_assert_cmpint (ABS ((gint) (row[128] & 0xff) - 0x0a), <=, 4);
	cairo_surface_destroy (surface);
	end ();
}

static void
test_largest_png (void)
{
	g_autofree gchar *said = NULL;

	begin ();
	put_launcher ("green", "green");
	put_png ("system/icons/hicolor/48x48/apps/green.png", 48);
	put_png ("system/icons/hicolor/256x256/apps/green.png", 256);
	put_launcher ("old", "old");
	put_png ("system/pixmaps/old.png", 64);
	g_assert_true (run ("--sync", &said, NULL));
	g_assert_true (there (BLUE "green.png"));
	g_assert_true (there (BLUE "old.png"));
	g_assert_nonnull (strstr (said, "3 made"));
	end ();
}

static void
test_by_hand (void)
{
	begin ();
	put_launcher ("hand", "hand");
	put ("system/icons/hicolor/scalable/apps/hand.svg", SIGN);
	put ("system/icons/Tare-blue/scalable/apps/hand.svg", SIGN);
	put ("system/icons/Tare-yellow/scalable/apps/hand.svg", SIGN);
	sync ();
	g_assert_false (there (BLUE "hand.png"));
	g_assert_false (there (YELLOW "hand.png"));
	g_assert_true (there (BLUE "one.png"));
	end ();
}

/* A launcher may name an icon that is no app's own: a folder, a drive. The theme draws many of those by
 * hand, not among its apps, and a made icon under the same name would hide the drawing everywhere. */
static void
test_by_hand_elsewhere (void)
{
	begin ();
	put_launcher ("shares", "folder-remote");
	put ("system/icons/Adwaita/scalable/places/folder-remote.svg", SIGN);
	/* Tare's blue theme has no folders of its own, since GNOME's are blue already. */
	put ("system/icons/Tare-yellow/scalable/places/folder-remote.svg", SIGN);
	put_launcher ("keys", "input-keyboard");
	put ("system/icons/Adwaita/scalable/devices/input-keyboard.svg", SIGN);
	put ("system/icons/Tare-blue/small/devices/input-keyboard.svg", SIGN);
	put_launcher ("disks", "drive-thing");
	put ("system/icons/Adwaita/scalable/devices/drive-thing.svg", SIGN);
	sync ();
	g_assert_false (there (BLUE "folder-remote.png"));
	g_assert_false (there (YELLOW "folder-remote.png"));
	g_assert_false (there (BLUE "input-keyboard.png"));

	/* One the theme does not draw is GNOME's own, and is made like any other. */
	g_assert_true (there (BLUE "drive-thing.png"));
	end ();
}

/* On a desktop that is not Tare, a person unpacks the theme in their own folder. Its drawings are by hand
 * there as anywhere, and the icons made beside them are not taken for drawings on the next run. */
static void
test_theme_of_the_persons_own (void)
{
	g_autofree gchar *said = NULL;

	begin ();
	put_launcher ("shares", "folder-remote");
	put ("system/icons/Adwaita/scalable/places/folder-remote.svg", SIGN);
	put ("home/data/icons/Tare-yellow/scalable/places/folder-remote.svg", SIGN);
	put ("home/data/icons/Tare-yellow/small/places/folder-remote.png", "small");
	sync ();
	g_assert_false (there (BLUE "folder-remote.png"));
	g_assert_true (there (BLUE "one.png"));
	g_assert_true (run ("--sync", &said, NULL));
	g_assert_true (there (BLUE "one.png"));
	g_assert_nonnull (strstr (said, "0 made, 1 kept, 0 removed"));
	end ();
}

static void
test_no_icon_to_make (void)
{
	g_autofree gchar *complained = NULL;

	begin ();
	put_launcher ("nowhere", "nowhere");
	put_launcher ("file", "/opt/thing/icon.png");
	put ("system/applications/bare.desktop", "[Desktop Entry]\nType=Application\nName=bare\nExec=true\n");
	g_assert_true (run ("--sync", NULL, &complained));
	g_assert_cmpstr (complained, ==, "");
	g_assert_false (there (BLUE "nowhere.png"));
	g_assert_true (there (BLUE "one.png"));
	end ();
}

static void
test_one_fails (void)
{
	g_autofree gchar *said = NULL;
	g_autofree gchar *complained = NULL;

	begin ();
	put_launcher ("broken", "broken");
	put ("system/icons/hicolor/scalable/apps/broken.svg", "these are words\n");
	g_assert_true (run ("--sync", &said, &complained));
	g_assert_nonnull (strstr (complained, "broken.svg"));
	g_assert_nonnull (strstr (said, "1 failed"));
	g_assert_false (there (BLUE "broken.png"));
	g_assert_true (there (BLUE "one.png"));
	end ();
}

static void
test_again (void)
{
	g_autofree gchar *said = NULL;

	begin ();
	sync ();
	make_old (BLUE "one.png");
	make_old ("home/data/icons/Tare-blue");
	g_assert_true (run ("--sync", &said, NULL));
	g_assert_true (is_old (BLUE "one.png"));
	g_assert_nonnull (strstr (said, "0 made"));

	/* Nothing changed, so the desktop is not told to read the theme again. */
	g_assert_true (is_old ("home/data/icons/Tare-blue"));
	end ();
}

static void
test_new_icon (void)
{
	begin ();
	sync ();
	make_old (BLUE "one.png");
	make_old ("home/data/icons/Tare-blue");
	put ("system/icons/hicolor/scalable/apps/one.svg",
	     "<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64'>"
	     "<rect x='4' y='4' width='56' height='56' fill='#33d17a'/>"
	     "<circle cx='32' cy='32' r='10' fill='#ffffff'/></svg>");
	sync ();
	g_assert_false (is_old (BLUE "one.png"));

	/* The desktop reads a theme again only when its folder is newer. */
	g_assert_false (is_old ("home/data/icons/Tare-blue"));
	end ();
}

static void
test_lost_icon_made_again (void)
{
	begin ();
	sync ();
	take (YELLOW "one.png");
	sync ();
	g_assert_true (there (YELLOW "one.png"));
	end ();
}

static void
test_app_gone (void)
{
	begin ();
	put_launcher ("two", "two");
	put ("system/icons/hicolor/scalable/apps/two.svg", SIGN);
	sync ();
	g_assert_true (there (YELLOW "two.png"));
	take ("system/applications/two.desktop");
	make_old ("home/data/icons/Tare-yellow");
	sync ();
	g_assert_false (there (BLUE "two.png"));
	g_assert_false (there (YELLOW "two.png"));
	g_assert_true (there (BLUE "one.png"));
	g_assert_false (is_old ("home/data/icons/Tare-yellow"));
	end ();
}

static void
test_now_by_hand (void)
{
	begin ();
	sync ();
	g_assert_true (there (BLUE "one.png"));
	put ("system/icons/Tare-blue/scalable/apps/one.svg", SIGN);
	put ("system/icons/Tare-yellow/scalable/apps/one.svg", SIGN);
	sync ();
	g_assert_false (there (BLUE "one.png"));
	g_assert_false (there (YELLOW "one.png"));
	end ();
}

static void
test_the_persons_own (void)
{
	g_autofree gchar *mine = NULL;

	begin ();
	put (BLUE "one.svg", SIGN);
	put_launcher ("two", "two");
	put ("system/icons/hicolor/scalable/apps/two.svg", SIGN);
	put (YELLOW "two.png", "mine");
	sync ();

	/* A drawing they put there themselves is the one they want, in that accent. */
	g_assert_false (there (BLUE "one.png"));
	g_assert_true (there (YELLOW "one.png"));
	mine = contents (YELLOW "two.png");
	g_assert_cmpstr (mine, ==, "mine");
	g_assert_true (there (BLUE "two.png"));

	/* And it is still theirs after the app has gone. */
	take ("system/applications/two.desktop");
	sync ();
	g_assert_true (there (YELLOW "two.png"));
	g_assert_false (there (BLUE "two.png"));
	end ();
}

static void
test_new_shades (void)
{
	begin ();
	sync ();
	make_old (BLUE "one.png");
	put ("shades",
	     "blue #3050e0 #93c0f5 #1b68c6 #438de6 #62a0ea #a4caee #afd4ff #c0d5ea\n"
	     "yellow #e5a50a #ffe189 #b98006 #f6bd33 #f8c854 #f5db9d #ffe8a8 #f0dfb5\n");
	sync ();
	g_assert_false (is_old (BLUE "one.png"));
	end ();
}

static void
test_remove (void)
{
	g_autofree gchar *mine = NULL;

	begin ();
	put (BLUE "mine.png", "mine");
	sync ();
	g_assert_true (run ("--remove", NULL, NULL));
	g_assert_false (there (BLUE "one.png"));
	g_assert_false (there (YELLOW "one.png"));
	mine = contents (BLUE "mine.png");
	g_assert_cmpstr (mine, ==, "mine");

	/* A folder it made and left empty goes too, and one that still holds something stays. */
	g_assert_false (there ("home/data/icons/Tare-yellow"));
	g_assert_false (there ("home/state/tare-icons"));

	/* And it can all be made again. */
	sync ();
	g_assert_true (there (YELLOW "one.png"));
	end ();
}

static void
test_no_theme (void)
{
	g_autofree gchar *complained = NULL;

	begin ();
	take ("shades");
	g_assert_true (run ("--sync", NULL, &complained));
	g_assert_cmpstr (complained, ==, "");
	g_assert_false (there ("home/data/icons"));
	end ();
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/sync/an app's icon is written in every accent", test_every_accent);
	g_test_add_func ("/sync/the largest picture an app has is the one used", test_largest_png);
	g_test_add_func ("/sync/a name the theme draws by hand is left to the theme", test_by_hand);
	g_test_add_func ("/sync/a name the theme draws as something other than an app is left to it", test_by_hand_elsewhere);
	g_test_add_func ("/sync/a theme in the person's own folder has its drawings left alone too", test_theme_of_the_persons_own);
	g_test_add_func ("/sync/an app with no icon to make is passed over quietly", test_no_icon_to_make);
	g_test_add_func ("/sync/one icon that fails is named and does not stop the rest", test_one_fails);
	g_test_add_func ("/sync/nothing is made again while nothing changes", test_again);
	g_test_add_func ("/sync/an app's new icon is made again", test_new_icon);
	g_test_add_func ("/sync/an icon that was lost is made again", test_lost_icon_made_again);
	g_test_add_func ("/sync/an app that is gone has its icons taken away", test_app_gone);
	g_test_add_func ("/sync/an app the theme starts to draw by hand loses the made icon", test_now_by_hand);
	g_test_add_func ("/sync/a picture the person put there is left alone", test_the_persons_own);
	g_test_add_func ("/sync/new shades in the theme make every icon again", test_new_shades);
	g_test_add_func ("/sync/--remove takes away what was made and nothing else", test_remove);
	g_test_add_func ("/sync/without Tare's theme nothing is done", test_no_theme);
	return g_test_run ();
}
