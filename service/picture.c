/* picture.c: an icon file as pixels, and pixels as one of Tare's icons.
 *
 * librsvg draws both ways. It reads an SVG itself and any other picture as the one image of a
 * small SVG, so every kind of icon comes out the same way: 256 pixels on its longer side. And it
 * draws the finished icon, because the shadow under it is an SVG filter, the same one the drawings
 * by hand use.
 *
 * SPDX-License-Identifier: MIT
 */
#include "picture.h"

#include <math.h>
#include <string.h>

#include <cairo.h>
#include <gio/gio.h>
#include <librsvg/rsvg.h>
#include <zlib.h>

/* What `rsvg-convert` draws at when it is told nothing, which is what the icon was drawn for. */
#define DPI 96.0

static RsvgHandle *
handle_for_image (const guint8 *data, gsize length, const gchar *mime, const gchar *before, const gchar *after,
		  GError **error)
{
	g_autofree gchar *encoded = g_base64_encode (data, length);
	g_autoptr(GString) svg = g_string_sized_new (strlen (encoded) + 512);

	g_string_append (svg, before);
	g_string_append_printf (svg, "href=\"data:%s;base64,", mime);
	g_string_append (svg, encoded);
	g_string_append (svg, after);
	return rsvg_handle_new_from_data ((const guint8 *) svg->str, svg->len, error);
}

/* The kind of picture some bytes are, told from how they begin. The system's list of kinds of
 * file would say too, but it is not always there to ask, and these are the kinds librsvg shows. */
static const gchar *
kind_of (const guint8 *data, gsize length)
{
	if (length >= 8 && memcmp (data, "\x89PNG\r\n\x1a\n", 8) == 0)
		return "image/png";
	if (length >= 3 && memcmp (data, "\xff\xd8\xff", 3) == 0)
		return "image/jpeg";
	if (length >= 6 && (memcmp (data, "GIF87a", 6) == 0 || memcmp (data, "GIF89a", 6) == 0))
		return "image/gif";
	if (length >= 12 && memcmp (data, "RIFF", 4) == 0 && memcmp (data + 8, "WEBP", 4) == 0)
		return "image/webp";
	return NULL;
}

static gboolean
is_svg (const gchar *path)
{
	return g_str_has_suffix (path, ".svg") || g_str_has_suffix (path, ".svgz");
}

/* Draws at the size given and gives the pixels as PNG keeps them: four bytes of red, green, blue
 * and alpha, the colour without the alpha's weight on it. cairo holds them the other way, and
 * this undoes it exactly as cairo's own PNG writer does. */
static guint8 *
drawn (RsvgHandle *handle, gdouble width, gdouble height, gint *out_width, gint *out_height, GError **error)
{
	RsvgRectangle viewport = { 0.0, 0.0, width, height };
	gint w = (gint) ceil (width), h = (gint) ceil (height);
	cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *cr = cairo_create (surface);
	gboolean ok = rsvg_handle_render_document (handle, cr, &viewport, error);
	guint8 *pixels = NULL;

	cairo_destroy (cr);
	if (ok && cairo_surface_status (surface) != CAIRO_STATUS_SUCCESS) {
		g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "cannot draw: %s",
			     cairo_status_to_string (cairo_surface_status (surface)));
		ok = FALSE;
	}
	if (ok) {
		const guint8 *data = cairo_image_surface_get_data (surface);
		gint stride = cairo_image_surface_get_stride (surface);

		cairo_surface_flush (surface);
		pixels = g_malloc ((gsize) 4 * w * h);
		for (gint y = 0; y < h; y++) {
			const guint32 *row = (const guint32 *) (gconstpointer) (data + (gsize) y * stride);
			guint8 *out = pixels + (gsize) 4 * w * y;

			for (gint x = 0; x < w; x++, out += 4) {
				guint32 pixel = row[x];
				guint alpha = pixel >> 24;

				if (alpha == 0) {
					out[0] = out[1] = out[2] = out[3] = 0;
					continue;
				}
				out[0] = (guint8) (((pixel >> 16 & 0xff) * 255 + alpha / 2) / alpha);
				out[1] = (guint8) (((pixel >> 8 & 0xff) * 255 + alpha / 2) / alpha);
				out[2] = (guint8) (((pixel & 0xff) * 255 + alpha / 2) / alpha);
				out[3] = (guint8) alpha;
			}
		}
		*out_width = w;
		*out_height = h;
	}
	cairo_surface_destroy (surface);
	return pixels;
}

/* Draws an icon %TARE_PICTURE_SIZE pixels on its longer side, in its own shape. */
static guint8 *
drawn_whole (RsvgHandle *handle, const gchar *path, gint *width, gint *height, GError **error)
{
	gdouble natural_width = 0.0, natural_height = 0.0, scale;
	guint8 *pixels;

	rsvg_handle_set_dpi (handle, DPI);
	if (!rsvg_handle_get_intrinsic_size_in_pixels (handle, &natural_width, &natural_height)) {
		/* It states no size of its own, so its size is what it draws. */
		RsvgRectangle unit = { 0.0, 0.0, 1.0, 1.0 }, ink;

		if (!rsvg_handle_get_geometry_for_layer (handle, NULL, &unit, &ink, NULL, error)) {
			g_prefix_error (error, "%s: ", path);
			return NULL;
		}
		natural_width = ink.width;
		natural_height = ink.height;
	}
	if (!(natural_width > 0.0 && natural_height > 0.0)) {
		g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "%s has no size", path);
		return NULL;
	}
	scale = MIN (TARE_PICTURE_SIZE / natural_width, TARE_PICTURE_SIZE / natural_height);
	pixels = drawn (handle, natural_width * scale, natural_height * scale, width, height, error);
	if (pixels == NULL)
		g_prefix_error (error, "%s: ", path);
	return pixels;
}

/**
 * tare_picture_read:
 * @path: an icon file: an SVG, or any picture librsvg can show
 * @width: (out): how wide it was drawn
 * @height: (out): how tall it was drawn
 * @error: return location for an error
 *
 * Draws an icon %TARE_PICTURE_SIZE pixels on its longer side, in its own shape.
 *
 * Returns: (transfer full): rows of red, green, blue and alpha with nothing between them, or
 *   %NULL with @error set
 */
guint8 *
tare_picture_read (const gchar *path, gint *width, gint *height, GError **error)
{
	RsvgHandle *handle;
	guint8 *pixels;

	g_return_val_if_fail (path != NULL && width != NULL && height != NULL, NULL);

	if (is_svg (path)) {
		g_autoptr(GFile) file = g_file_new_for_path (path);

		handle = rsvg_handle_new_from_gfile_sync (file, RSVG_HANDLE_FLAGS_NONE, NULL, error);
	} else {
		g_autofree gchar *data = NULL;
		g_autofree gchar *before = NULL;
		const gchar *mime;
		gsize length = 0;

		if (!g_file_get_contents (path, &data, &length, error))
			return NULL;
		mime = kind_of ((const guint8 *) data, length);
		if (mime == NULL) {
			g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "%s is not a picture", path);
			return NULL;
		}
		before = g_strdup_printf ("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\">"
					  "<image width=\"%d\" height=\"%d\" ",
					  TARE_PICTURE_SIZE, TARE_PICTURE_SIZE, TARE_PICTURE_SIZE, TARE_PICTURE_SIZE);
		handle = handle_for_image ((const guint8 *) data, length, mime, before, "\"/></svg>", error);
	}
	if (handle == NULL) {
		/* librsvg says what is wrong with a file, and not which file. */
		g_prefix_error (error, "%s: ", path);
		return NULL;
	}
	pixels = drawn_whole (handle, path, width, height, error);
	g_object_unref (handle);
	return pixels;
}

static void
append_chunk (GByteArray *png, const gchar *kind, const guint8 *body, guint length)
{
	guint32 size = GUINT32_TO_BE (length);
	guint32 check = (guint32) crc32 (crc32 (0, (const Bytef *) kind, 4), body, length);

	check = GUINT32_TO_BE (check);
	g_byte_array_append (png, (const guint8 *) &size, 4);
	g_byte_array_append (png, (const guint8 *) kind, 4);
	if (length > 0)
		g_byte_array_append (png, body, length);
	g_byte_array_append (png, (const guint8 *) &check, 4);
}

/* A PNG of pixels exactly as they are. cairo's writer would first hold them its own way, which
 * rounds the colour of every pixel that is partly clear. */
static GByteArray *
png_of (const guint8 *pixels, gint width, gint height)
{
	GByteArray *png = g_byte_array_new ();
	gsize row = (gsize) 4 * width + 1, length = row * height;
	g_autofree guint8 *raw = g_malloc (length);
	uLongf packed_length = compressBound (length);
	g_autofree guint8 *packed = g_malloc (packed_length);
	guint8 header[13] = { 0, 0, 0, 0, 0, 0, 0, 0, 8, 6, 0, 0, 0 };
	guint32 size;

	for (gint y = 0; y < height; y++) {
		raw[row * y] = 0;
		memcpy (raw + row * y + 1, pixels + (gsize) 4 * width * y, row - 1);
	}
	/* It is read back at once, so how small it gets does not matter and how soon does. */
	compress2 (packed, &packed_length, raw, length, 1);

	size = GUINT32_TO_BE ((guint32) width);
	memcpy (header, &size, 4);
	size = GUINT32_TO_BE ((guint32) height);
	memcpy (header + 4, &size, 4);
	g_byte_array_append (png, (const guint8 *) "\x89PNG\r\n\x1a\n", 8);
	append_chunk (png, "IHDR", header, sizeof header);
	append_chunk (png, "IDAT", packed, (guint) packed_length);
	append_chunk (png, "IEND", NULL, 0);
	return png;
}

/* The canvas of Tare's drawings by hand and the shadow they lie on, with its list of things to use left
 * open. */
#define CANVAS \
	"<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 128 128\" width=\"128\" height=\"128\">" \
	"<defs><filter id=\"sh\" x=\"-20%\" y=\"-20%\" width=\"140%\" height=\"150%\"><feDropShadow dx=\"0\" " \
	"dy=\"3\" stdDeviation=\"3.5\" flood-color=\"#000\" flood-opacity=\"0.32\"/></filter>"

/* The part of a picture that shows something: all of it when nothing does. */
static void
shown_in (const guint8 *pixels, gint width, gint height, gint *left, gint *top, gint *wide, gint *tall)
{
	gint x0 = width, y0 = height, x1 = -1, y1 = -1;

	for (gint y = 0; y < height; y++) {
		for (gint x = 0; x < width; x++) {
			if (pixels[4 * ((gsize) width * y + x) + 3] < 128)
				continue;
			x0 = MIN (x0, x);
			x1 = MAX (x1, x);
			y0 = MIN (y0, y);
			y1 = MAX (y1, y);
		}
	}
	if (x1 < 0) {
		x0 = y0 = 0;
		x1 = width - 1;
		y1 = height - 1;
	}
	*left = x0;
	*top = y0;
	*wide = x1 - x0 + 1;
	*tall = y1 - y0 + 1;
}

static cairo_status_t
append_written (void *closure, const unsigned char *data, unsigned int length)
{
	g_byte_array_append (closure, data, length);
	return CAIRO_STATUS_SUCCESS;
}

/**
 * tare_picture_write:
 * @pixels: rows of red, green, blue and alpha with nothing between them
 * @width: how wide the picture is
 * @height: how tall it is
 * @on_tile: whether the picture is a sign for Tare's tile, and not an icon whole
 * @path: the PNG file to write
 * @error: return location for an error
 *
 * Writes a picture as one of Tare's icons: at the size the drawings by hand have in their
 * canvas, with their shadow under it. A sign goes in the middle of the graphite tile the
 * drawings by hand have. The file is whole or not there at all, never half
 * written, because the desktop may read it at any moment.
 *
 * Returns: whether it was written
 */
gboolean
tare_picture_write (const guint8 *pixels, gint width, gint height, gboolean on_tile, const gchar *path,
		    GError **error)
{
	g_autoptr(GByteArray) png = NULL;
	g_autoptr(GByteArray) written = g_byte_array_new ();
	RsvgHandle *handle;
	RsvgRectangle viewport = { 0.0, 0.0, TARE_PICTURE_SIZE, TARE_PICTURE_SIZE };
	cairo_surface_t *surface;
	cairo_status_t status;
	cairo_t *cr;
	gboolean ok;

	g_return_val_if_fail (pixels != NULL && width > 0 && height > 0 && path != NULL, FALSE);

	png = png_of (pixels, width, height);
	if (on_tile) {
		gint left, top, wide, tall;
		g_autoptr(GString) before = g_string_new (CANVAS);

		/* Only what the picture shows goes on the tile, so every sign is as large as the next. */
		shown_in (pixels, width, height, &left, &top, &wide, &tall);
		g_string_append_printf (before,
					"<linearGradient id=\"g\" gradientUnits=\"userSpaceOnUse\" x1=\"0\" "
					"y1=\"14\" x2=\"0\" y2=\"114\"><stop offset=\"0\" stop-color=\"#77757e\"/>"
					"<stop offset=\"1\" stop-color=\"#3d3846\"/></linearGradient></defs>"
					"<g filter=\"url(#sh)\"><rect x=\"14\" y=\"14\" width=\"100\" "
					"height=\"100\" rx=\"22\" fill=\"url(#g)\"/></g><svg x=\"32\" y=\"32\" "
					"width=\"64\" height=\"64\" viewBox=\"%d %d %d %d\"><image width=\"%d\" "
					"height=\"%d\" ",
					left, top, wide, tall, width, height);
		handle = handle_for_image (png->data, png->len, "image/png", before->str, "\"/></svg></svg>",
					   error);
	} else {
		handle = handle_for_image (png->data, png->len, "image/png",
					   CANVAS "</defs><image x=\"10\" y=\"10\" width=\"108\" height=\"108\" "
					   "filter=\"url(#sh)\" ",
					   "\"/></svg>", error);
	}
	if (handle == NULL)
		return FALSE;
	rsvg_handle_set_dpi (handle, DPI);

	surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, TARE_PICTURE_SIZE, TARE_PICTURE_SIZE);
	cr = cairo_create (surface);
	ok = rsvg_handle_render_document (handle, cr, &viewport, error);
	cairo_destroy (cr);
	g_object_unref (handle);
	if (ok) {
		status = cairo_surface_write_to_png_stream (surface, append_written, written);
		if (status != CAIRO_STATUS_SUCCESS) {
			g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "cannot make %s: %s", path,
				     cairo_status_to_string (status));
			ok = FALSE;
		}
	}
	cairo_surface_destroy (surface);
	return ok && g_file_set_contents_full (path, (const gchar *) written->data, written->len,
					       G_FILE_SET_CONTENTS_CONSISTENT, 0644, error);
}

static gboolean
shade_of (const gchar *text, guint8 *shade)
{
	if (text == NULL || text[0] != '#' || strlen (text) != 7)
		return FALSE;
	for (gint i = 0; i < 3; i++) {
		gint high = g_ascii_xdigit_value (text[1 + 2 * i]), low = g_ascii_xdigit_value (text[2 + 2 * i]);

		if (high < 0 || low < 0)
			return FALSE;
		shade[i] = (guint8) (high << 4 | low);
	}
	return TRUE;
}

static void
accent_free (gpointer data)
{
	TareAccent *accent = data;

	g_free (accent->name);
	g_free (accent);
}

/**
 * tare_accents_load:
 * @path: the theme's file of shades: a line for each accent, with its name, its colour, a
 *   lighter shade and a darker one, then the shades of its folders
 * @error: return location for an error
 *
 * Returns: (transfer full) (element-type TareAccent): the theme's accents in the file's order,
 *   or %NULL with @error set
 */
GPtrArray *
tare_accents_load (const gchar *path, GError **error)
{
	g_autoptr(GPtrArray) accents = g_ptr_array_new_with_free_func (accent_free);
	g_autofree gchar *text = NULL;
	g_auto(GStrv) lines = NULL;

	g_return_val_if_fail (path != NULL, NULL);

	if (!g_file_get_contents (path, &text, NULL, error))
		return NULL;
	lines = g_strsplit (text, "\n", -1);
	for (gsize i = 0; lines[i] != NULL; i++) {
		g_auto(GStrv) words = g_strsplit (lines[i], " ", 5);
		TareShades shades;

		if (g_strv_length (words) < 4 || !shade_of (words[1], shades.base) ||
		    !shade_of (words[2], shades.light) || !shade_of (words[3], shades.dark))
			continue;
		g_ptr_array_add (accents, g_new (TareAccent, 1));
		((TareAccent *) g_ptr_array_index (accents, accents->len - 1))->name = g_strdup (words[0]);
		((TareAccent *) g_ptr_array_index (accents, accents->len - 1))->shades = shades;
	}
	return g_steal_pointer (&accents);
}

/**
 * tare_shades_load:
 * @path: the theme's file of shades
 * @accent: the accent's name, such as `blue`
 * @shades: (out): its three shades
 * @error: return location for an error
 *
 * Returns: whether the file has the accent
 */
gboolean
tare_shades_load (const gchar *path, const gchar *accent, TareShades *shades, GError **error)
{
	g_autoptr(GPtrArray) accents = NULL;

	g_return_val_if_fail (path != NULL && accent != NULL && shades != NULL, FALSE);

	accents = tare_accents_load (path, error);
	if (accents == NULL)
		return FALSE;
	for (guint i = 0; i < accents->len; i++) {
		const TareAccent *each = g_ptr_array_index (accents, i);

		if (g_str_equal (each->name, accent)) {
			*shades = each->shades;
			return TRUE;
		}
	}
	g_set_error (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND, "%s has no shades for %s", path, accent);
	return FALSE;
}
