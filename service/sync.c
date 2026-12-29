/* sync.c: the icons of a person's apps, kept in their icon theme.
 *
 * Every app that has a launcher here gets its own icon in Tare's colours, as a PNG in the
 * person's own folder of each of Tare's themes, where it comes before the app's icon and after
 * nothing: a name the installed theme draws by hand is left to the theme, and so is a picture
 * the person put in that folder themselves. Each accent has its theme, so each gets the icon, and
 * changing the accent needs nothing made.
 *
 * A list of what was made is kept, with the file each icon came from. It is how a later run
 * knows what is up to date, and which files are its own to write over and to take away. It never
 * touches a file that is not on the list.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sync.h"

#include <string.h>
#include <sys/file.h>
#include <unistd.h>
#include <utime.h>

#include <gio/gio.h>
#include <glib/gstdio.h>

#include "picture.h"
#include "recolour.h"

/* The first line of the list begins with this, and goes on with the sum of the theme's shades. */
#define RULES "tare-icons " TARE_RECOLOUR_RULES

/* More workers than this are not faster: the drawing is short and the disk is one. */
#define WORKERS 8

/* An icon that was made: a line of the list. */
typedef struct {
	gchar *name;
	gchar *source;
	gchar *stamp;		/* when the source was written and how long it is */
	GStrv accents;		/* the accents it was written in */
} Made;

/* An icon to make, and how making it went. */
typedef struct {
	gchar *name;
	gchar *source;
	gchar *stamp;
	GPtrArray *accents;	/* (element-type TareAccent) (transfer container): those to write */
	GStrv written;
	GError *error;
} Job;

static void
made_free (gpointer data)
{
	Made *made = data;

	g_free (made->name);
	g_free (made->source);
	g_free (made->stamp);
	g_strfreev (made->accents);
	g_free (made);
}

static void
job_free (gpointer data)
{
	Job *job = data;

	g_free (job->name);
	g_free (job->source);
	g_free (job->stamp);
	g_ptr_array_unref (job->accents);
	g_strfreev (job->written);
	g_clear_error (&job->error);
	g_free (job);
}

static gchar *
state_folder (void)
{
	return g_build_filename (g_get_user_state_dir (), "tare-icons", NULL);
}

/* The folder of the person's own that one of Tare's themes reads app icons from. */
static gchar *
apps_folder (const gchar *accent)
{
	g_autofree gchar *theme = g_strconcat ("Tare-", accent, NULL);

	return g_build_filename (g_get_user_data_dir (), "icons", theme, "scalable", "apps", NULL);
}

static gchar *
icon_file (const gchar *accent, const gchar *name, const gchar *ending)
{
	g_autofree gchar *folder = apps_folder (accent);
	g_autofree gchar *file = g_strconcat (name, ending, NULL);

	return g_build_filename (folder, file, NULL);
}

/* Holds the list for this run: a second run waits here until the first has written it. */
static gint
lock (GError **error)
{
	g_autofree gchar *folder = state_folder ();
	g_autofree gchar *path = g_build_filename (folder, "lock", NULL);
	gint fd;

	if (g_mkdir_with_parents (folder, 0700) != 0 || (fd = g_open (path, O_RDWR | O_CREAT | O_CLOEXEC, 0600)) < 0) {
		g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (errno), "cannot keep a list in %s: %s",
			     folder, g_strerror (errno));
		return -1;
	}
	while (flock (fd, LOCK_EX) != 0 && errno == EINTR)
		;
	return fd;
}

/* The list of the run before, by name, and whether it was made by these rules and shades. */
static GHashTable *
load_list (const gchar *first_line, gboolean *current)
{
	GHashTable *list = g_hash_table_new_full (g_str_hash, g_str_equal, NULL, made_free);
	g_autofree gchar *folder = state_folder ();
	g_autofree gchar *path = g_build_filename (folder, "made", NULL);
	g_autofree gchar *text = NULL;
	g_auto(GStrv) lines = NULL;

	*current = FALSE;
	if (!g_file_get_contents (path, &text, NULL, NULL))
		return list;
	lines = g_strsplit (text, "\n", -1);
	*current = lines[0] != NULL && first_line != NULL && g_str_equal (lines[0], first_line);
	for (gsize i = 1; lines[0] != NULL && lines[i] != NULL; i++) {
		g_auto(GStrv) fields = g_strsplit (lines[i], "\t", -1);
		Made *made;

		if (g_strv_length (fields) != 4)
			continue;
		made = g_new0 (Made, 1);
		made->name = g_strdup (fields[0]);
		made->source = g_strdup (fields[1]);
		made->stamp = g_strdup (fields[2]);
		made->accents = g_strsplit (fields[3], ",", -1);
		g_hash_table_replace (list, made->name, made);
	}
	return list;
}

static gboolean
save_list (const gchar *first_line, GPtrArray *lines, GError **error)
{
	g_autofree gchar *folder = state_folder ();
	g_autofree gchar *path = g_build_filename (folder, "made", NULL);
	g_autoptr(GString) text = g_string_new (first_line);

	g_string_append_c (text, '\n');
	g_ptr_array_sort_values (lines, (GCompareFunc) strcmp);
	for (guint i = 0; i < lines->len; i++) {
		g_string_append (text, g_ptr_array_index (lines, i));
		g_string_append_c (text, '\n');
	}
	return g_file_set_contents (path, text->str, (gssize) text->len, error);
}

static gchar *
list_line (const gchar *name, const gchar *source, const gchar *stamp, GStrv accents)
{
	g_autofree gchar *joined = g_strjoinv (",", accents);

	return g_strdup_printf ("%s\t%s\t%s\t%s", name, source, stamp, joined);
}

/* Where the system keeps what it shares, the person's own first. */
static GPtrArray *
data_folders (void)
{
	GPtrArray *folders = g_ptr_array_new_with_free_func (g_free);
	const gchar *const *system = g_get_system_data_dirs ();

	g_ptr_array_add (folders, g_strdup (g_get_user_data_dir ()));
	/* Apps a person installs for themselves from Flatpak show their launchers and icons here. */
	g_ptr_array_add (folders, g_build_filename (g_get_user_data_dir (), "flatpak", "exports", "share", NULL));
	for (gsize i = 0; system[i] != NULL; i++)
		g_ptr_array_add (folders, g_strdup (system[i]));
	return folders;
}

static gboolean
is_file (const gchar *path)
{
	return g_file_test (path, G_FILE_TEST_IS_REGULAR);
}

/* Whether a theme's folder is the theme itself, unpacked there, and not only the person's own
 * additions to a theme the system has: the theme itself comes with the file that describes it. */
static gboolean
installed_here (const gchar *theme_folder)
{
	g_autofree gchar *index = g_build_filename (theme_folder, "index.theme", NULL);

	return g_file_test (index, G_FILE_TEST_EXISTS);
}

/* Adds the name of every drawing in one theme's folder, which keeps them by size and then by kind.
 * In the person's own folder the PNGs among the apps are passed over: those are the icons made
 * here, or pictures of the person's own, which are looked at one accent at a time. */
static void
add_drawings (GHashTable *names, const gchar *theme_folder, gboolean own)
{
	g_autoptr(GDir) sizes = g_dir_open (theme_folder, 0, NULL);
	const gchar *size;

	while (sizes != NULL && (size = g_dir_read_name (sizes)) != NULL) {
		g_autofree gchar *size_path = g_build_filename (theme_folder, size, NULL);
		g_autoptr(GDir) kinds = g_dir_open (size_path, 0, NULL);
		const gchar *kind;

		while (kinds != NULL && (kind = g_dir_read_name (kinds)) != NULL) {
			g_autofree gchar *kind_path = g_build_filename (size_path, kind, NULL);
			g_autoptr(GDir) drawings = g_dir_open (kind_path, 0, NULL);
			const gchar *file;

			while (drawings != NULL && (file = g_dir_read_name (drawings)) != NULL) {
				const gchar *dot = strrchr (file, '.');

				if (dot == NULL || (!g_str_equal (dot, ".svg") && !g_str_equal (dot, ".png")))
					continue;
				if (own && g_str_equal (dot, ".png") && g_str_equal (size, "scalable") &&
				    g_str_equal (kind, "apps"))
					continue;
				if (own && g_str_equal (dot, ".svg") && g_str_equal (size, "scalable") &&
				    g_str_equal (kind, "apps") && !installed_here (theme_folder))
					continue;
				g_hash_table_add (names, g_strndup (file, (gsize) (dot - file)));
			}
		}
	}
}

/* Every name the installed theme draws by hand, whatever it draws it as: an app, a folder, a
 * drive. A made icon under one of them would come before the drawing wherever the name is used.
 * A name one accent's theme draws is left alone in all of them: the blue theme has no folders,
 * because GNOME's own are blue already, and those are not to be made over either. */
static GHashTable *
names_by_hand (GPtrArray *accents)
{
	GHashTable *names = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	const gchar *const *system = g_get_system_data_dirs ();

	for (guint a = 0; a < accents->len; a++) {
		const TareAccent *accent = g_ptr_array_index (accents, a);
		g_autofree gchar *theme = g_strconcat ("Tare-", accent->name, NULL);
		g_autofree gchar *own = g_build_filename (g_get_user_data_dir (), "icons", theme, NULL);

		for (gsize i = 0; system[i] != NULL; i++) {
			g_autofree gchar *folder = g_build_filename (system[i], "icons", theme, NULL);

			add_drawings (names, folder, FALSE);
		}
		/* On a desktop that is not Tare the theme is unpacked in the person's own folder. */
		add_drawings (names, own, TRUE);
	}
	return names;
}

/* An app's own icon: the drawing if it has one, or else its largest picture. */
static gchar *
own_icon (const gchar *name, GPtrArray *folders)
{
	static const gint sizes[] = { 512, 256, 192, 128, 96, 72, 64, 48 };
	g_autofree gchar *svg = g_strconcat (name, ".svg", NULL);
	g_autofree gchar *png = g_strconcat (name, ".png", NULL);

	for (guint i = 0; i < folders->len; i++) {
		g_autofree gchar *path = g_build_filename (g_ptr_array_index (folders, i), "icons", "hicolor",
							   "scalable", "apps", svg, NULL);

		if (is_file (path))
			return g_steal_pointer (&path);
	}
	for (gsize s = 0; s < G_N_ELEMENTS (sizes); s++) {
		g_autofree gchar *size = g_strdup_printf ("%dx%d", sizes[s], sizes[s]);

		for (guint i = 0; i < folders->len; i++) {
			g_autofree gchar *path = g_build_filename (g_ptr_array_index (folders, i), "icons", "hicolor",
								   size, "apps", png, NULL);

			if (is_file (path))
				return g_steal_pointer (&path);
		}
	}
	/* Some launchers name one of GNOME's own icons, which are kept by kind. */
	for (guint i = 0; i < folders->len; i++) {
		g_autofree gchar *kinds = g_build_filename (g_ptr_array_index (folders, i), "icons", "Adwaita",
							    "scalable", NULL);
		g_autoptr(GDir) dir = g_dir_open (kinds, 0, NULL);
		g_autoptr(GPtrArray) names = g_ptr_array_new_with_free_func (g_free);
		const gchar *kind;

		while (dir != NULL && (kind = g_dir_read_name (dir)) != NULL)
			g_ptr_array_add (names, g_strdup (kind));
		/* in the same order every time, whatever order the disk gives them in */
		g_ptr_array_sort_values (names, (GCompareFunc) strcmp);
		for (guint k = 0; k < names->len; k++) {
			g_autofree gchar *path = g_build_filename (kinds, g_ptr_array_index (names, k), svg, NULL);

			if (is_file (path))
				return g_steal_pointer (&path);
		}
	}
	for (guint i = 0; i < folders->len; i++) {
		const gchar *files[] = { svg, png };

		for (gsize f = 0; f < G_N_ELEMENTS (files); f++) {
			g_autofree gchar *path = g_build_filename (g_ptr_array_index (folders, i), "pixmaps", files[f],
								   NULL);

			if (is_file (path))
				return g_steal_pointer (&path);
		}
	}
	return NULL;
}

/* The name of the icon of every launcher here, each with the file of the app's own icon. Names
 * the theme draws by hand are not among them, nor are those with no icon to work from. */
static GHashTable *
wanted_icons (GPtrArray *accents)
{
	GHashTable *wanted = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
	g_autoptr(GHashTable) by_hand = names_by_hand (accents);
	g_autoptr(GPtrArray) folders = data_folders ();

	for (guint i = 0; i < folders->len; i++) {
		g_autofree gchar *launchers = g_build_filename (g_ptr_array_index (folders, i), "applications", NULL);
		g_autoptr(GDir) dir = g_dir_open (launchers, 0, NULL);
		const gchar *file;

		while (dir != NULL && (file = g_dir_read_name (dir)) != NULL) {
			g_autofree gchar *path = g_build_filename (launchers, file, NULL);
			g_autoptr(GKeyFile) launcher = g_key_file_new ();
			g_autofree gchar *name = NULL;
			gchar *source;

			if (!g_str_has_suffix (file, ".desktop") ||
			    !g_key_file_load_from_file (launcher, path, G_KEY_FILE_NONE, NULL))
				continue;
			name = g_key_file_get_string (launcher, "Desktop Entry", "Icon", NULL);
			/* An icon named by its file is not looked for in a theme, so no theme can change it. */
			if (name == NULL || name[0] == '\0' || strchr (name, '/') != NULL ||
			    strpbrk (name, "\t\n") != NULL || g_str_has_suffix (name, "-symbolic") ||
			    g_hash_table_contains (wanted, name) || g_hash_table_contains (by_hand, name))
				continue;
			source = own_icon (name, folders);
			if (source != NULL)
				g_hash_table_insert (wanted, g_steal_pointer (&name), source);
		}
	}
	return wanted;
}

static gchar *
stamp_of (const gchar *path)
{
	GStatBuf buf;

	if (g_stat (path, &buf) != 0)
		return g_strdup ("gone");
	return g_strdup_printf ("%" G_GINT64_FORMAT ".%09ld %" G_GINT64_FORMAT, (gint64) buf.st_mtim.tv_sec,
				(long) buf.st_mtim.tv_nsec, (gint64) buf.st_size);
}

/* One icon in each of its accents. It runs in a worker, and touches nothing but its own job. */
static void
make (gpointer data, gpointer user_data)
{
	Job *job = data;
	g_autofree guint8 *pixels = NULL;
	g_autofree guint8 *painted = NULL;
	g_autoptr(TareParts) parts = NULL;
	g_autoptr(GStrvBuilder) written = g_strv_builder_new ();
	gint width = 0, height = 0;

	(void) user_data;
	pixels = tare_picture_read (job->source, &width, &height, &job->error);
	if (pixels == NULL)
		return;
	parts = tare_parts_new (pixels, width, height, 4 * width);
	if (parts == NULL) {
		g_set_error (&job->error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "%s shows nothing", job->source);
		return;
	}
	painted = g_malloc ((gsize) 4 * width * height);
	for (guint i = 0; i < job->accents->len; i++) {
		const TareAccent *accent = g_ptr_array_index (job->accents, i);
		g_autofree gchar *folder = apps_folder (accent->name);
		g_autofree gchar *path = icon_file (accent->name, job->name, ".png");
		g_autoptr(GError) error = NULL;

		tare_parts_paint (parts, &accent->shades, painted, 4 * width);
		if (g_mkdir_with_parents (folder, 0755) != 0)
			g_set_error (&error, G_FILE_ERROR, g_file_error_from_errno (errno), "cannot make %s: %s",
				     folder, g_strerror (errno));
		else if (tare_picture_write (painted, width, height, tare_parts_get_on_tile (parts), path, &error))
			g_strv_builder_add (written, accent->name);
		if (error != NULL && job->error == NULL)
			job->error = g_steal_pointer (&error);
	}
	job->written = g_strv_builder_end (written);
}

/* Takes away the icons of one line of the list, and notes the accents whose folders changed. */
static void
take_away (const Made *made, GHashTable *changed)
{
	for (gsize i = 0; made->accents[i] != NULL; i++) {
		g_autofree gchar *path = icon_file (made->accents[i], made->name, ".png");

		if (g_remove (path) == 0)
			g_hash_table_add (changed, g_strdup (made->accents[i]));
	}
}

/* The desktop reads a theme again only when the theme's own folder is newer than it knew. */
static void
tell_desktop (GHashTable *changed)
{
	GHashTableIter iter;
	gpointer accent;

	g_hash_table_iter_init (&iter, changed);
	while (g_hash_table_iter_next (&iter, &accent, NULL)) {
		g_autofree gchar *theme = g_strconcat ("Tare-", accent, NULL);
		g_autofree gchar *folder = g_build_filename (g_get_user_data_dir (), "icons", theme, NULL);

		g_utime (folder, NULL);
	}
}

/**
 * tare_sync_run:
 * @shades_file: the installed theme's file of shades
 * @result: (out): what was done
 * @error: return location for an error
 *
 * Brings the icons of the apps here up to date in every accent. An icon that cannot be made is
 * said on the standard error and counted, and the app keeps its own. Without Tare's theme
 * there is nothing to do, and that is not an error.
 *
 * Returns: %FALSE only when the list of what was made cannot be kept
 */
gboolean
tare_sync_run (const gchar *shades_file, TareSyncResult *result, GError **error)
{
	g_autoptr(GPtrArray) accents = NULL;
	g_autoptr(GPtrArray) jobs = g_ptr_array_new_with_free_func (job_free);
	g_autoptr(GPtrArray) lines = g_ptr_array_new_with_free_func (g_free);
	g_autoptr(GHashTable) list = NULL;
	g_autoptr(GHashTable) wanted = NULL;
	g_autoptr(GHashTable) changed = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	g_autofree gchar *shades_text = NULL;
	g_autofree gchar *shades_sum = NULL;
	g_autofree gchar *first_line = NULL;
	GHashTableIter iter;
	gpointer key, value;
	gboolean current, saved;
	GThreadPool *workers;
	gsize length = 0;
	gint held;

	g_return_val_if_fail (shades_file != NULL && result != NULL, FALSE);

	memset (result, 0, sizeof *result);
	if (!g_file_get_contents (shades_file, &shades_text, &length, NULL))
		return TRUE;
	accents = tare_accents_load (shades_file, NULL);
	if (accents == NULL || accents->len == 0)
		return TRUE;
	/* New shades are a new look, as new rules are. */
	shades_sum = g_compute_checksum_for_data (G_CHECKSUM_SHA256, (const guchar *) shades_text, length);
	first_line = g_strconcat (RULES, " ", shades_sum, NULL);

	held = lock (error);
	if (held < 0)
		return FALSE;
	list = load_list (first_line, &current);
	wanted = wanted_icons (accents);

	g_hash_table_iter_init (&iter, wanted);
	while (g_hash_table_iter_next (&iter, &key, &value)) {
		const gchar *name = key, *source = value;
		const Made *made = g_hash_table_lookup (list, name);
		g_autoptr(GPtrArray) mine = g_ptr_array_new ();
		g_autofree gchar *stamp = stamp_of (source);
		gboolean same = made != NULL && current && g_str_equal (made->source, source) &&
				g_str_equal (made->stamp, stamp);
		Job *job;

		/* The accents this icon goes in: all but those where the person has a picture of their
		 * own under its name, which is a drawing, or a PNG that is not on the list. */
		for (guint i = 0; i < accents->len; i++) {
			TareAccent *accent = g_ptr_array_index (accents, i);
			g_autofree gchar *svg = icon_file (accent->name, name, ".svg");
			g_autofree gchar *png = icon_file (accent->name, name, ".png");
			gboolean ours = made != NULL && g_strv_contains ((const gchar *const *) made->accents, accent->name);

			if (g_file_test (svg, G_FILE_TEST_EXISTS) || (!ours && g_file_test (png, G_FILE_TEST_EXISTS))) {
				same = same && !ours;
				continue;
			}
			same = same && ours && is_file (png);
			g_ptr_array_add (mine, accent);
		}
		if (same && made != NULL && g_strv_length (made->accents) == mine->len) {
			g_ptr_array_add (lines, list_line (name, source, stamp, made->accents));
			result->kept++;
			continue;
		}
		job = g_new0 (Job, 1);
		job->name = g_strdup (name);
		job->source = g_strdup (source);
		job->stamp = g_steal_pointer (&stamp);
		job->accents = g_steal_pointer (&mine);
		g_ptr_array_add (jobs, job);
	}

	workers = g_thread_pool_new (make, NULL, (gint) CLAMP (g_get_num_processors (), 1, WORKERS), FALSE, NULL);
	for (guint i = 0; i < jobs->len; i++)
		g_thread_pool_push (workers, g_ptr_array_index (jobs, i), NULL);
	g_thread_pool_free (workers, FALSE, TRUE);

	for (guint i = 0; i < jobs->len; i++) {
		Job *job = g_ptr_array_index (jobs, i);
		const Made *made = g_hash_table_lookup (list, job->name);

		/* What it had in an accent it no longer goes in is taken away: it was made before the
		 * person put their own picture there. */
		for (gsize a = 0; made != NULL && made->accents[a] != NULL; a++) {
			g_autofree gchar *path = icon_file (made->accents[a], job->name, ".png");
			g_autofree gchar *svg = icon_file (made->accents[a], job->name, ".svg");

			if (job->written != NULL && g_strv_contains ((const gchar *const *) job->written, made->accents[a]))
				continue;
			if (job->error == NULL && g_file_test (svg, G_FILE_TEST_EXISTS) && g_remove (path) == 0)
				g_hash_table_add (changed, g_strdup (made->accents[a]));
		}
		if (job->error != NULL) {
			g_printerr ("tare-icons: %s\n", job->error->message);
			result->failed++;
			/* What was made of it before is still there and still on the list, with the
			 * stamp of the file as it is now left out, so that the next run tries again. */
			if (job->written == NULL || job->written[0] == NULL) {
				if (made != NULL)
					g_ptr_array_add (lines, list_line (made->name, made->source, "failed", made->accents));
				continue;
			}
		} else {
			result->made++;
		}
		for (gsize a = 0; job->written[a] != NULL; a++)
			g_hash_table_add (changed, g_strdup (job->written[a]));
		g_ptr_array_add (lines, list_line (job->name, job->source, job->error == NULL ? job->stamp : "failed",
						   job->written));
	}

	/* An app that is gone, or one the theme now draws by hand, has no use for its icons. */
	g_hash_table_iter_init (&iter, list);
	while (g_hash_table_iter_next (&iter, &key, &value)) {
		if (g_hash_table_contains (wanted, key))
			continue;
		take_away (value, changed);
		result->removed++;
	}

	saved = save_list (first_line, lines, error);
	tell_desktop (changed);
	close (held);
	return saved;
}

/* Removes a folder when nothing is left in it, and then the same for those it was in, up to the
 * person's folder of icons. */
static void
remove_if_empty (const gchar *accent)
{
	g_autofree gchar *folder = apps_folder (accent);

	for (gint i = 0; i < 3 && g_rmdir (folder) == 0; i++) {
		gchar *parent = g_path_get_dirname (folder);

		g_free (folder);
		folder = parent;
	}
}

/**
 * tare_sync_remove:
 * @error: return location for an error
 *
 * Takes away every icon on the list and the list itself, and nothing that is not on it.
 *
 * Returns: whether the list could be read and removed
 */
gboolean
tare_sync_remove (GError **error)
{
	g_autofree gchar *folder = state_folder ();
	g_autofree gchar *made_path = g_build_filename (folder, "made", NULL);
	g_autofree gchar *lock_path = g_build_filename (folder, "lock", NULL);
	g_autoptr(GHashTable) list = NULL;
	g_autoptr(GHashTable) changed = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	GHashTableIter iter;
	gpointer accent, value;
	gboolean current;
	gint held;

	if (!g_file_test (folder, G_FILE_TEST_IS_DIR))
		return TRUE;
	held = lock (error);
	if (held < 0)
		return FALSE;
	list = load_list (NULL, &current);
	g_hash_table_iter_init (&iter, list);
	while (g_hash_table_iter_next (&iter, NULL, &value)) {
		const Made *made = value;

		take_away (made, changed);
		for (gsize i = 0; made->accents[i] != NULL; i++)
			g_hash_table_add (changed, g_strdup (made->accents[i]));
	}
	g_hash_table_iter_init (&iter, changed);
	while (g_hash_table_iter_next (&iter, &accent, NULL))
		remove_if_empty (accent);
	tell_desktop (changed);

	g_remove (made_path);
	g_remove (lock_path);
	close (held);
	g_rmdir (folder);
	return TRUE;
}
