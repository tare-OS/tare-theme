/* test-picture.c: reading an icon file and writing one of Tare's icons.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cairo.h>
#include <glib.h>
#include <glib/gstdio.h>

#include "picture.h"

static gchar *folder;

static gchar *
file_with (const gchar *name, const gchar *text)
{
	gchar *path = g_build_filename (folder, name, NULL);

	g_assert_true (g_file_set_contents (path, text, -1, NULL));
	return path;
}

static void
assert_pixel (const guint8 *pixels, gint width, gint x, gint y, guint32 rgba)
{
	const guint8 *p = pixels + 4 * (y * width + x);

	g_assert_cmphex ((guint32) p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3], ==, rgba);
}

/* The alpha of one pixel of a PNG file, and its colour without the alpha's weight on it. */
static guint
alpha_at (cairo_surface_t *surface, gint x, gint y, guint32 *rgb)
{
	const guint32 *row = (const guint32 *) (gpointer) (cairo_image_surface_get_data (surface) +
							   y * cairo_image_surface_get_stride (surface));
	guint alpha = row[x] >> 24;

	if (rgb != NULL && alpha > 0)
		*rgb = (((row[x] >> 16 & 0xff) * 255 + alpha / 2) / alpha) << 16 |
		       (((row[x] >> 8 & 0xff) * 255 + alpha / 2) / alpha) << 8 |
		       ((row[x] & 0xff) * 255 + alpha / 2) / alpha;
	return alpha;
}

static void
test_svg (void)
{
	g_autofree gchar *path = file_with ("square.svg",
		"<svg xmlns='http://www.w3.org/2000/svg' width='64' height='64'>"
		"<rect x='16' y='16' width='32' height='32' fill='#e01b24'/></svg>");
	g_autoptr(GError) error = NULL;
	gint width = 0, height = 0;
	g_autofree guint8 *pixels = tare_picture_read (path, &width, &height, &error);

	g_assert_no_error (error);
	g_assert_nonnull (pixels);
	g_assert_cmpint (width, ==, 256);
	g_assert_cmpint (height, ==, 256);
	assert_pixel (pixels, width, 128, 128, 0xe01b24ff);
	assert_pixel (pixels, width, 8, 8, 0x00000000);
}

static void
test_svg_shape (void)
{
	g_autofree gchar *path = file_with ("wide.svg",
		"<svg xmlns='http://www.w3.org/2000/svg' width='200' height='100'>"
		"<rect width='200' height='100' fill='#3584e4'/></svg>");
	g_autoptr(GError) error = NULL;
	gint width = 0, height = 0;
	g_autofree guint8 *pixels = tare_picture_read (path, &width, &height, &error);

	g_assert_no_error (error);
	g_assert_nonnull (pixels);
	g_assert_cmpint (width, ==, 256);
	g_assert_cmpint (height, ==, 128);
	assert_pixel (pixels, width, 250, 120, 0x3584e4ff);
}

static void
test_png (void)
{
	g_autofree gchar *path = g_build_filename (folder, "small.png", NULL);
	cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 48, 48);
	cairo_t *cr = cairo_create (surface);
	g_autoptr(GError) error = NULL;
	gint width = 0, height = 0;
	g_autofree guint8 *pixels = NULL;

	cairo_set_source_rgb (cr, 0x33 / 255.0, 0xd1 / 255.0, 0x7a / 255.0);
	cairo_paint (cr);
	cairo_destroy (cr);
	g_assert_cmpint (cairo_surface_write_to_png (surface, path), ==, CAIRO_STATUS_SUCCESS);
	cairo_surface_destroy (surface);

	pixels = tare_picture_read (path, &width, &height, &error);
	g_assert_no_error (error);
	g_assert_nonnull (pixels);
	g_assert_cmpint (width, ==, 256);
	g_assert_cmpint (height, ==, 256);
	assert_pixel (pixels, width, 128, 128, 0x33d17aff);
}

static void
test_not_a_picture (void)
{
	g_autofree gchar *path = file_with ("words.svg", "these are words\n");
	g_autofree gchar *missing = g_build_filename (folder, "missing.png", NULL);
	g_autoptr(GError) error = NULL;
	gint width = 0, height = 0;

	g_assert_null (tare_picture_read (path, &width, &height, &error));
	g_assert_nonnull (error);
	g_clear_error (&error);
	g_assert_null (tare_picture_read (missing, &width, &height, &error));
	g_assert_nonnull (error);
}

static void
test_write (void)
{
	g_autofree gchar *path = g_build_filename (folder, "made.png", NULL);
	g_autofree guint8 *pixels = g_malloc (4 * 256 * 256);
	g_autoptr(GError) error = NULL;
	cairo_surface_t *surface;
	guint32 rgb = 0;

	for (gint i = 0; i < 256 * 256; i++) {
		pixels[4 * i] = 0x3d;
		pixels[4 * i + 1] = 0x38;
		pixels[4 * i + 2] = 0x46;
		pixels[4 * i + 3] = 0xff;
	}
	g_assert_true (tare_picture_write (pixels, 256, 256, FALSE, path, &error));
	g_assert_no_error (error);

	surface = cairo_image_surface_create_from_png (path);
	g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
	g_assert_cmpint (cairo_image_surface_get_width (surface), ==, 256);
	g_assert_cmpint (cairo_image_surface_get_height (surface), ==, 256);

	/* The picture fills 108 of the drawing's 128 units, as the drawings by hand do. The
	 * shadow's filter works in another colour space, and the way there and back may move a
	 * colour by one step. */
	g_assert_cmpuint (alpha_at (surface, 128, 128, &rgb), ==, 255);
	g_assert_cmpint (ABS ((gint) (rgb >> 16) - 0x3d), <=, 1);
	g_assert_cmpint (ABS ((gint) (rgb >> 8 & 0xff) - 0x38), <=, 1);
	g_assert_cmpint (ABS ((gint) (rgb & 0xff) - 0x46), <=, 1);
	g_assert_cmpuint (alpha_at (surface, 28, 128, &rgb), ==, 255);
	g_assert_cmpuint (alpha_at (surface, 227, 128, &rgb), ==, 255);
	g_assert_cmpuint (alpha_at (surface, 2, 2, NULL), ==, 0);

	/* The shadow falls below it: more of it under the picture than over it, and it is black. */
	g_assert_cmpuint (alpha_at (surface, 128, 244, &rgb), >, 20);
	g_assert_cmphex (rgb, ==, 0x000000);
	g_assert_cmpuint (alpha_at (surface, 128, 244, NULL), >, alpha_at (surface, 128, 11, NULL) + 20);
	cairo_surface_destroy (surface);
}

/* A sign sits in the middle of Tare's tile, wherever it was in its own picture, and the tile is the one
 * the drawings by hand have: graphite, lighter at its top, with round corners. */
static void
test_write_on_tile (void)
{
	g_autofree gchar *path = g_build_filename (folder, "sign.png", NULL);
	g_autofree guint8 *pixels = g_malloc0 (4 * 256 * 256);
	g_autoptr(GError) error = NULL;
	cairo_surface_t *surface;
	guint32 rgb = 0, top = 0, bottom = 0;

	for (gint y = 10; y < 90; y++) {
		for (gint x = 10; x < 90; x++) {
			guint8 *pixel = pixels + 4 * (256 * y + x);

			pixel[0] = 0x35;
			pixel[1] = 0x84;
			pixel[2] = 0xe4;
			pixel[3] = 0xff;
		}
	}
	g_assert_true (tare_picture_write (pixels, 256, 256, TRUE, path, &error));
	g_assert_no_error (error);

	surface = cairo_image_surface_create_from_png (path);
	g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
	g_assert_cmpint (cairo_image_surface_get_width (surface), ==, 256);

	g_assert_cmpuint (alpha_at (surface, 128, 128, &rgb), ==, 255);
	g_assert_cmpint (ABS ((gint) (rgb & 0xff) - 0xe4), <=, 1);
	g_assert_cmpint (ABS ((gint) (rgb >> 16) - 0x35), <=, 1);

	/* Beside the sign and over and under it there is tile, darker lower down. */
	g_assert_cmpuint (alpha_at (surface, 128, 40, &top), ==, 255);
	g_assert_cmpuint (alpha_at (surface, 128, 216, &bottom), ==, 255);
	g_assert_cmpuint (alpha_at (surface, 44, 128, &rgb), ==, 255);
	g_assert_cmpuint (top >> 16, >, (bottom >> 16) + 0x20);
	g_assert_cmpuint (top >> 16, <=, 0x77);
	g_assert_cmpuint (bottom >> 16, >=, 0x3d);

	/* Its corners are round, and nothing of the sign is left where it was. */
	g_assert_cmpuint (alpha_at (surface, 31, 31, NULL), <, 60);
	g_assert_cmpuint (alpha_at (surface, 12, 12, NULL), <, 30);
	cairo_surface_destroy (surface);
}

static void
test_write_fails (void)
{
	g_autofree gchar *path = g_build_filename (folder, "no-such-folder", "made.png", NULL);
	g_autofree guint8 *pixels = g_malloc0 (4 * 16 * 16);
	g_autoptr(GError) error = NULL;

	g_assert_false (tare_picture_write (pixels, 16, 16, FALSE, path, &error));
	g_assert_nonnull (error);
}

static void
test_shades (void)
{
	g_autofree gchar *path = file_with ("shades",
		"blue #3584e4 #93c0f5 #1b68c6 #438de6 #62a0ea #a4caee #afd4ff #c0d5ea\n"
		"yellow #e5a50a #ffe189 #b98006 #f6bd33 #f8c854 #f5db9d #ffe8a8 #f0dfb5\n");
	g_autoptr(GError) error = NULL;
	TareShades shades;

	g_assert_true (tare_shades_load (path, "yellow", &shades, &error));
	g_assert_no_error (error);
	g_assert_cmpmem (shades.base, 3, "\xe5\xa5\x0a", 3);
	g_assert_cmpmem (shades.light, 3, "\xff\xe1\x89", 3);
	g_assert_cmpmem (shades.dark, 3, "\xb9\x80\x06", 3);

	g_assert_false (tare_shades_load (path, "mauve", &shades, &error));
	g_assert_nonnull (error);
}

static void
test_accents (void)
{
	g_autofree gchar *path = file_with ("accents",
		"blue #3584e4 #93c0f5 #1b68c6 #438de6 #62a0ea #a4caee #afd4ff #c0d5ea\n"
		"\n"
		"yellow #e5a50a #ffe189 #b98006 #f6bd33 #f8c854 #f5db9d #ffe8a8 #f0dfb5\n");
	g_autofree gchar *missing = g_build_filename (folder, "no-shades", NULL);
	g_autoptr(GError) error = NULL;
	g_autoptr(GPtrArray) accents = tare_accents_load (path, &error);
	const TareAccent *accent;

	g_assert_no_error (error);
	g_assert_nonnull (accents);
	g_assert_cmpuint (accents->len, ==, 2);
	accent = g_ptr_array_index (accents, 1);
	g_assert_cmpstr (accent->name, ==, "yellow");
	g_assert_cmpmem (accent->shades.dark, 3, "\xb9\x80\x06", 3);

	g_assert_null (tare_accents_load (missing, &error));
	g_assert_error (error, G_FILE_ERROR, G_FILE_ERROR_NOENT);
}

int
main (int argc, char **argv)
{
	g_autoptr(GError) error = NULL;
	int result;

	g_test_init (&argc, &argv, NULL);
	folder = g_dir_make_tmp ("tare-icons-test-XXXXXX", &error);
	g_assert_no_error (error);

	g_test_add_func ("/picture/an SVG is drawn at 256 pixels", test_svg);
	g_test_add_func ("/picture/an SVG that is not square keeps its shape", test_svg_shape);
	g_test_add_func ("/picture/a PNG is drawn at 256 pixels", test_png);
	g_test_add_func ("/picture/a file that is not a picture is an error", test_not_a_picture);
	g_test_add_func ("/picture/the finished icon has Tare's margin and shadow", test_write);
	g_test_add_func ("/picture/a sign is written in the middle of Tare's tile", test_write_on_tile);
	g_test_add_func ("/picture/an icon that cannot be written is an error", test_write_fails);
	g_test_add_func ("/picture/an accent's three shades come from the shades file", test_shades);
	g_test_add_func ("/picture/every accent of the theme is listed in the file's order", test_accents);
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
