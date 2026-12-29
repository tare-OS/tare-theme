/* The rules that sort an icon into its parts and paint them, on pictures small enough to read here.
 *
 * SPDX-License-Identifier: MIT
 */
#include "recolour.h"

#include <locale.h>

#define SIDE 64

static const TareShades yellow = { { 0xb9, 0x80, 0x06 }, { 0xe5, 0xa5, 0x0a }, { 0xff, 0xe1, 0x89 } };
static const TareShades blue = { { 0x1b, 0x68, 0xc6 }, { 0x35, 0x84, 0xe4 }, { 0x93, 0xc0, 0xf5 } };

typedef struct {
	guint8 pixels[SIDE * SIDE * 4];
} Picture;

/* A square of one colour from (x0, y0) up to, and not with, (x1, y1). */
static void
fill (Picture *picture, gint x0, gint y0, gint x1, gint y1, guint32 rgb)
{
	for (gint y = y0; y < y1; y++) {
		for (gint x = x0; x < x1; x++) {
			guint8 *pixel = picture->pixels + 4 * (y * SIDE + x);
			pixel[0] = rgb >> 16;
			pixel[1] = rgb >> 8;
			pixel[2] = rgb;
			pixel[3] = 0xff;
		}
	}
}

static guint32
painted (const Picture *picture, gint x, gint y)
{
	const guint8 *pixel = picture->pixels + 4 * (y * SIDE + x);

	g_assert_cmpuint (pixel[3], ==, 0xff);
	return (guint32) pixel[0] << 16 | (guint32) pixel[1] << 8 | pixel[2];
}

static void
paint (const Picture *picture, const TareShades *shades, Picture *out, const gchar *accent)
{
	g_autoptr(TareParts) parts = tare_parts_new (picture->pixels, SIDE, SIDE, SIDE * 4);

	g_assert_nonnull (parts);
	g_assert_nonnull (strstr (tare_parts_get_report (parts), accent));
	memset (out, 0, sizeof *out);
	tare_parts_paint (parts, shades, out->pixels, SIDE * 4);
}

/* A blue square with a white sign: the square becomes graphite, lighter at its top than at its bottom, and the
 * sign takes the accent. */
static void
test_sign_on_a_colour (void)
{
	Picture picture = { 0 }, out;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 24, 24, 40, 40, 0xffffff);
	paint (&picture, &yellow, &out, "accent: the grey that stands out");

	g_assert_cmphex (painted (&out, 8, 8), ==, 0x77757e);
	g_assert_cmphex (painted (&out, 8, 55), ==, 0x3d3846);
	g_assert_cmphex (painted (&out, 30, 30), ==, 0xe5a50a);
	/* nothing is painted where the icon had nothing */
	g_assert_cmpuint (out.pixels[3], ==, 0);
}

/* The same parts in another accent: only the sign changes. */
static void
test_each_accent (void)
{
	Picture picture = { 0 }, out;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 24, 24, 40, 40, 0xffffff);
	paint (&picture, &blue, &out, "accent: the grey that stands out");

	g_assert_cmphex (painted (&out, 8, 8), ==, 0x77757e);
	g_assert_cmphex (painted (&out, 30, 30), ==, 0x3584e4);
}

/* A part of another colour takes the accent before a white one does, which is then a light grey. */
static void
test_another_colour_first (void)
{
	Picture picture = { 0 }, out;
	guint32 white;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 16, 16, 32, 32, 0xffffff);
	fill (&picture, 36, 36, 48, 48, 0xe01b24);
	paint (&picture, &yellow, &out, "accent: another colour");

	g_assert_cmphex (painted (&out, 40, 40), ==, 0xe5a50a);
	white = painted (&out, 20, 20);
	g_assert_cmpuint (white >> 16, >, 0xc0);
	g_assert_cmpuint ((white >> 16) - (white & 0xff), <, 8);
}

/* A black body, as a terminal's screen, stays the darker of Tare's graphites. */
static void
test_a_dark_body (void)
{
	Picture picture = { 0 }, out;

	fill (&picture, 8, 8, 56, 56, 0x1e1e1e);
	fill (&picture, 16, 16, 28, 28, 0x33d17a);
	paint (&picture, &yellow, &out, "accent: another colour");

	g_assert_cmphex (painted (&out, 8, 8), ==, 0x4a4652);
	g_assert_cmphex (painted (&out, 8, 55), ==, 0x2a2535);
	g_assert_cmphex (painted (&out, 20, 20), ==, 0xe5a50a);
}

/* One flat colour and nothing else takes the accent whole, as a tint would. */
static void
test_one_flat_colour (void)
{
	Picture picture = { 0 }, out;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	paint (&picture, &yellow, &out, "accent: all of it");

	g_assert_cmphex (painted (&out, 30, 30), ==, 0xe5a50a);
}

/* A picture that shows nothing has no parts. */
static void
test_nothing_shown (void)
{
	Picture picture = { 0 };

	g_assert_null (tare_parts_new (picture.pixels, SIDE, SIDE, SIDE * 4));
}

/* One colour with only shading pressed into it has no part to give the accent to. Tracing the shading in
 * the accent leaves thin lines that say nothing, so all of it is the sign, and it asks for Tare's tile to
 * sit on. */
static void
test_one_colour_with_shading (void)
{
	Picture picture = { 0 }, out;
	g_autoptr(TareParts) parts = NULL;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 16, 30, 48, 31, 0x5a9cee);
	parts = tare_parts_new (picture.pixels, SIDE, SIDE, SIDE * 4);
	g_assert_nonnull (parts);
	g_assert_nonnull (strstr (tare_parts_get_report (parts), "accent: all of it, as a sign on a tile"));
	g_assert_true (tare_parts_get_on_tile (parts));

	/* The sign is in the accent, and the shading is still there as a lighter line. */
	memset (&out, 0, sizeof out);
	tare_parts_paint (parts, &yellow, out.pixels, SIDE * 4);
	g_assert_cmphex (painted (&out, 12, 12), ==, painted (&out, 50, 50));
	g_assert_cmpuint (painted (&out, 12, 12) >> 16, >, 0xb0);
	g_assert_cmpuint (painted (&out, 12, 12) & 0xff, <, 0x60);
	g_assert_cmpuint (painted (&out, 32, 30) >> 8 & 0xff, >, painted (&out, 12, 12) >> 8 & 0xff);
}

/* An icon with a part for the accent keeps its own shape, and wants no tile. */
static void
test_no_tile_for_parts (void)
{
	Picture picture = { 0 };
	g_autoptr(TareParts) parts = NULL;

	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 24, 24, 40, 40, 0xffffff);
	parts = tare_parts_new (picture.pixels, SIDE, SIDE, SIDE * 4);
	g_assert_nonnull (parts);
	g_assert_false (tare_parts_get_on_tile (parts));
}

/* The reading of the parts is for a log, and reads the same in every language: some write a half as 0,5. */
static void
test_report_in_another_language (void)
{
	Picture picture = { 0 };
	g_autoptr(TareParts) parts = NULL;

	if (setlocale (LC_NUMERIC, "de_DE.UTF-8") == NULL && setlocale (LC_NUMERIC, "pt_PT.UTF-8") == NULL) {
		g_test_skip ("no language here writes numbers with a comma");
		return;
	}
	fill (&picture, 8, 8, 56, 56, 0x3584e4);
	fill (&picture, 24, 24, 40, 40, 0xffffff);
	parts = tare_parts_new (picture.pixels, SIDE, SIDE, SIDE * 4);
	setlocale (LC_NUMERIC, "C");

	g_assert_nonnull (parts);
	g_assert_nonnull (strstr (tare_parts_get_report (parts), "body as light as 0."));
}

gint
main (gint argc, gchar **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/recolour/a sign on a colour takes the accent", test_sign_on_a_colour);
	g_test_add_func ("/recolour/each accent paints the sign in its own colour", test_each_accent);
	g_test_add_func ("/recolour/another colour takes the accent before a white", test_another_colour_first);
	g_test_add_func ("/recolour/a dark body keeps the darker graphite", test_a_dark_body);
	g_test_add_func ("/recolour/one flat colour takes the accent whole", test_one_flat_colour);
	g_test_add_func ("/recolour/a picture that shows nothing has no parts", test_nothing_shown);
	g_test_add_func ("/recolour/one colour with shading is a sign for a tile", test_one_colour_with_shading);
	g_test_add_func ("/recolour/an icon with a part for the accent wants no tile", test_no_tile_for_parts);
	g_test_add_func ("/recolour/the reading of the parts is the same in every language", test_report_in_another_language);
	return g_test_run ();
}
