/* main.c: tare-icons, the command.
 *
 * SPDX-License-Identifier: MIT
 */
#include <locale.h>

#include <glib.h>

#include "picture.h"
#include "recolour.h"
#include "sync.h"

/* One icon, from its file to the finished picture, saying how its parts were read. */
static gboolean
draw (const gchar *source, const gchar *made, const TareShades *shades, GError **error)
{
	g_autofree guint8 *pixels = NULL;
	g_autoptr(TareParts) parts = NULL;
	gint width = 0, height = 0;

	pixels = tare_picture_read (source, &width, &height, error);
	if (pixels == NULL)
		return FALSE;
	parts = tare_parts_new (pixels, width, height, 4 * width);
	if (parts == NULL) {
		g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_INVAL, "%s shows nothing", source);
		return FALSE;
	}
	tare_parts_paint (parts, shades, pixels, 4 * width);
	if (!tare_picture_write (pixels, width, height, tare_parts_get_on_tile (parts), made, error))
		return FALSE;
	g_print ("%s\n", tare_parts_get_report (parts));
	return TRUE;
}

int
main (int argc, char **argv)
{
	g_autofree gchar *accent = NULL;
	g_autofree gchar *shades_file = NULL;
	g_auto(GStrv) files = NULL;
	gboolean one = FALSE, sync = FALSE, remove = FALSE;
	const GOptionEntry entries[] = {
		{ "draw", 0, 0, G_OPTION_ARG_NONE, &one, "Draw the icon in SOURCE as the PNG file MADE, and say how its parts were read", NULL },
		{ "sync", 0, 0, G_OPTION_ARG_NONE, &sync, "Bring the icons of the apps here up to date in every accent, and leave", NULL },
		{ "remove", 0, 0, G_OPTION_ARG_NONE, &remove, "Take away every icon --sync made", NULL },
		{ "accent", 0, 0, G_OPTION_ARG_STRING, &accent, "The accent to draw in, such as blue", "NAME" },
		{ "shades", 0, 0, G_OPTION_ARG_FILENAME, &shades_file, "The theme's file of shades, if not " SHADES, "FILE" },
		{ G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_FILENAME_ARRAY, &files, NULL, "[SOURCE MADE]" },
		G_OPTION_ENTRY_NULL
	};
	g_autoptr(GOptionContext) context = g_option_context_new ("- app icons in Tare's colours");
	g_autoptr(GError) error = NULL;
	TareShades shades;

	setlocale (LC_ALL, "");
	g_option_context_add_main_entries (context, entries, NULL);
	if (!g_option_context_parse (context, &argc, &argv, &error)) {
		g_printerr ("tare-icons: %s\n", error->message);
		return 2;
	}
	if (shades_file == NULL)
		shades_file = g_strdup (SHADES);
	if (sync || remove) {
		TareSyncResult result = { 0 };

		if (one || files != NULL || (sync && remove)) {
			g_printerr ("tare-icons: --sync and --remove each go alone\n");
			return 2;
		}
		if (!(sync ? tare_sync_run (shades_file, &result, &error) : tare_sync_remove (&error))) {
			g_printerr ("tare-icons: %s\n", error->message);
			return 1;
		}
		if (sync)
			g_print ("%d made, %d kept, %d removed, %d failed\n", result.made, result.kept,
				 result.removed, result.failed);
		return 0;
	}
	if (!one || accent == NULL || files == NULL || g_strv_length (files) != 2) {
		g_printerr ("tare-icons: use --sync, --remove, or --accent NAME --draw SOURCE MADE\n");
		return 2;
	}
	if (!tare_shades_load (shades_file, accent, &shades, &error) ||
	    !draw (files[0], files[1], &shades, &error)) {
		g_printerr ("tare-icons: %s\n", error->message);
		return 1;
	}
	return 0;
}
