/* recolour.c: an app's own icon in Tare's colours, by its parts.
 *
 * The rule is the one a hand follows when it recolours a logo. The icon's pixels are sorted into groups of one
 * colour: its hues, and its blacks, greys and whites. The largest group is the body and becomes Tare's graphite,
 * with its own shades as shades of graphite. One smaller part takes the accent: a part of another colour, or else a
 * small lighter shade of the body's colour, or else the grey or white that stands out most. A grey that goes around
 * the icon is its frame and does not take the accent, but what it has inside the icon does. Every other group
 * becomes a grey, lighter or darker than the body as it was in the icon, and large ones a clear step apart. An icon
 * of one colour all over has no part for the accent: it takes the accent whole. When it has shading pressed into
 * it, it is a sign and asks for Tare's tile to sit on, since a sign in the accent alone is not one of Tare's icons.
 *
 * The sums below are made in a fixed order, pixel after pixel and group after group as each was first met, so that
 * the same icon gives the same picture on every computer.
 *
 * SPDX-License-Identifier: MIT
 */
#include "recolour.h"

#include <math.h>

#define HUES 72		/* groups of hue are found in steps of 5 degrees */
#define LUMAS 32	/* and groups of brightness in 32 steps */
#define PART 0.025	/* a group smaller than this share of the icon is a detail, not a part */

/* A group's key: whether it is one of hue or of grey, its number, and its shade of the largest group (0 where that
 * was not split). Two keys of the same kind and number are shades of one colour. */
#define KEYS 512
#define KEY(kind, number, shade) ((guint16) ((kind) << 8 | (number) << 4 | (shade)))
#define KEY_IS_HUE(key) (((key) >> 8) == 0)
#define KEY_NUMBER(key) (((key) >> 4) & 15)
#define KEY_SHADE(key) ((key) & 15)
#define SAME_COLOUR(a, b) (((a) >> 4) == ((b) >> 4))

typedef enum {
	ROLE_NONE,
	ROLE_BODY,
	ROLE_ACCENT,
	ROLE_SHADE,
	ROLE_DARK,
	ROLE_LIGHT,
} RoleKind;

typedef struct {
	RoleKind kind;
	gdouble value;
} Role;

struct _TareParts {
	gint width, height, count;
	gint top, tall;		/* the first row that shows something, and how many rows follow it */
	guint8 *alpha;
	gdouble *luma;		/* how bright each pixel is */
	gdouble *colour;	/* how much of a colour it is: none for a grey */
	guint16 *with_colour;	/* its group as a colour */
	guint16 *without;	/* and as a grey */
	guint8 *over;		/* the pixels that take the accent whatever their group, or NULL */
	gdouble over_mean;
	gboolean on_tile;	/* a sign of one colour, for Tare's tile */
	gboolean known[KEYS];
	gdouble mean[KEYS];
	Role role[KEYS];
	gdouble tile_top[3], tile_bottom[3];
	gchar *report;
};

static const gdouble TILE_TOP[3] = { 0x77, 0x75, 0x7e }, TILE_BOTTOM[3] = { 0x3d, 0x38, 0x46 };
static const gdouble DARK_TOP[3] = { 0x4a, 0x46, 0x52 }, DARK_BOTTOM[3] = { 0x2a, 0x25, 0x35 };
static const gdouble THREE_BOTTOM[3] = { 0x33, 0x2e, 0x3c };

/* Adwaita's greys, as brightness and colour. */
static const struct {
	gdouble level;
	gdouble colour[3];
} GREYS[] = {
	{ 0.00, { 0x1a, 0x16, 0x24 } }, { 0.13, { 0x24, 0x1f, 0x31 } }, { 0.23, { 0x3d, 0x38, 0x46 } },
	{ 0.37, { 0x5e, 0x5c, 0x64 } }, { 0.47, { 0x77, 0x75, 0x7e } }, { 0.60, { 0x9a, 0x99, 0x96 } },
	{ 0.75, { 0xc0, 0xbf, 0xbc } }, { 0.87, { 0xde, 0xdd, 0xda } }, { 0.96, { 0xf6, 0xf5, 0xf4 } },
	{ 1.00, { 0xff, 0xff, 0xff } },
};

/* The groups as they are measured: how much of the icon each is and how bright, in the order each was first met. */
typedef struct {
	gboolean present[KEYS];
	gdouble area[KEYS];
	gdouble light[KEYS];
	guint16 order[KEYS];
	gint n;
} Measure;

static inline gdouble
clamp01 (gdouble value)
{
	return MIN (1.0, MAX (0.0, value));
}

static inline void
lerp (const gdouble *a, const gdouble *b, gdouble t, gdouble *out)
{
	for (gint i = 0; i < 3; i++)
		out[i] = a[i] + (b[i] - a[i]) * t;
}

static void
grey (gdouble level, gdouble *out)
{
	level = clamp01 (level);
	for (gsize i = 0; i + 1 < G_N_ELEMENTS (GREYS); i++) {
		if (level <= GREYS[i + 1].level) {
			lerp (GREYS[i].colour, GREYS[i + 1].colour,
			      (level - GREYS[i].level) / (GREYS[i + 1].level - GREYS[i].level), out);
			return;
		}
	}
	memcpy (out, GREYS[G_N_ELEMENTS (GREYS) - 1].colour, 3 * sizeof (gdouble));
}

/* The step of hue of a colour, of HUES around the circle. */
static gint
hue_step (gdouble r, gdouble g, gdouble b)
{
	gdouble high = MAX (r, MAX (g, b)), low = MIN (r, MIN (g, b)), range = high - low;
	gdouble rc, gc, bc, hue;

	if (low == high)
		return 0;
	rc = (high - r) / range;
	gc = (high - g) / range;
	bc = (high - b) / range;
	if (r == high)
		hue = bc - gc;
	else if (g == high)
		hue = 2.0 + rc - bc;
	else
		hue = 4.0 + gc - rc;
	hue = fmod (hue / 6.0, 1.0);
	if (hue < 0)
		hue += 1.0;
	return (gint) (hue * HUES) % HUES;
}

static inline gint
luma_step (gdouble luma)
{
	return MIN (LUMAS - 1, (gint) (luma * LUMAS));
}

/* Sorts the steps of a count into groups, one for each peak that a valley parts from the others. Sets the group of
 * every step and returns how many groups there are. A count of hues goes around; one of brightness does not. */
static gint
groups_of (const gdouble *counts, gint steps, gboolean around, gint *group)
{
	/* Hues are smoothed over 10 degrees each way. Brightness is smoothed less, or two flat shades would run
	 * together and count as one. */
	static const gint wide[5] = { 1, 2, 3, 2, 1 }, narrow[5] = { 0, 1, 2, 1, 0 };
	const gint *weights = around ? wide : narrow;
	const gint apart = around ? steps / 12 : steps / 8;
	gdouble smooth[HUES], highest = 0;
	gint peaks[HUES], n_peaks = 0, kept[HUES], n_kept = 0, edges[HUES];

#define COUNT(i) (around ? counts[(((i) % steps) + steps) % steps] : ((i) >= 0 && (i) < steps ? counts[i] : 0.0))
#define LEVEL(i) (around ? smooth[(((i) % steps) + steps) % steps] : ((i) >= 0 && (i) < steps ? smooth[i] : 0.0))
	for (gint i = 0; i < steps; i++) {
		gdouble sum = 0;
		gint total = 0;

		for (gint j = 0; j < 5; j++) {
			sum += weights[j] * COUNT (i + j - 2);
			total += weights[j];
		}
		smooth[i] = sum / total;
	}
	for (gint i = 0; i < steps; i++) {
		highest = i == 0 ? smooth[i] : MAX (highest, smooth[i]);
		group[i] = 0;
	}

	/* The peaks, the highest first, and of two as high the one that comes first. */
	for (gint i = 0; i < steps; i++) {
		gint at;

		if (!(smooth[i] > 0 && smooth[i] >= LEVEL (i - 1) && smooth[i] > LEVEL (i + 1)))
			continue;
		for (at = n_peaks; at > 0 && smooth[peaks[at - 1]] < smooth[i]; at--)
			peaks[at] = peaks[at - 1];
		peaks[at] = i;
		n_peaks++;
	}
#undef COUNT
#undef LEVEL

	for (gint p = 0; p < n_peaks; p++) {
		gint peak = peaks[p];
		gboolean alone = TRUE;

		if (smooth[peak] < 0.02 * highest)
			continue;
		for (gint k = 0; k < n_kept && alone; k++) {
			gint other = kept[k], low = MIN (peak, other), high = MAX (peak, other), length;
			gdouble lowest;

			/* The steps from one to the other, the short way. */
			if (!around || high - low <= steps / 2) {
				length = high - low + 1;
				lowest = smooth[low];
				for (gint i = low; i <= high; i++)
					lowest = MIN (lowest, smooth[i]);
			} else {
				length = low + steps + 1 - high;
				lowest = smooth[high];
				for (gint i = high; i <= low + steps; i++)
					lowest = MIN (lowest, smooth[i % steps]);
			}
			alone = length > apart && lowest <= 0.5 * MIN (smooth[peak], smooth[other]);
		}
		if (alone)
			kept[n_kept++] = peak;
	}
	if (n_kept < 2)
		return n_kept;
	for (gint i = 1; i < n_kept; i++) {
		gint peak = kept[i], at;

		for (at = i; at > 0 && kept[at - 1] > peak; at--)
			kept[at] = kept[at - 1];
		kept[at] = peak;
	}

	/* An edge is the lowest step between two peaks that are next to each other, going up. */
	for (gint k = 0; k + 1 < n_kept; k++) {
		edges[k] = kept[k];
		for (gint i = kept[k]; i <= kept[k + 1]; i++) {
			if (smooth[i] < smooth[edges[k]])
				edges[k] = i;
		}
	}
	if (!around) {
		for (gint i = 0; i < steps; i++) {
			for (gint k = 0; k + 1 < n_kept; k++)
				group[i] += edges[k] < i;
		}
		return n_kept;
	}
	edges[n_kept - 1] = kept[n_kept - 1];
	for (gint i = kept[n_kept - 1]; i <= kept[0] + steps; i++) {
		if (smooth[i % steps] < smooth[edges[n_kept - 1]])
			edges[n_kept - 1] = i % steps;
	}
	for (gint number = 0; number < n_kept; number++) {
		/* A group is the steps after the edge before its peak, up to the edge after it. */
		gint i = (edges[(number + n_kept - 1) % n_kept] + 1) % steps;

		for (gint turn = 0; turn < steps; turn++) {
			group[i] = number;
			if (i == edges[number])
				break;
			i = (i + 1) % steps;
		}
	}
	return n_kept;
}

static void
measure (const TareParts *parts, const gint *shown, gint n_shown, Measure *found)
{
	memset (found, 0, sizeof *found);
	for (gint s = 0; s < n_shown; s++) {
		gint i = shown[s];
		guint16 keys[2] = { parts->with_colour[i], parts->without[i] };
		gdouble weights[2] = { parts->colour[i], 1 - parts->colour[i] };

		for (gint k = 0; k < 2; k++) {
			if (weights[k] == 0)
				continue;
			if (!found->present[keys[k]]) {
				found->present[keys[k]] = TRUE;
				found->order[found->n++] = keys[k];
			}
			found->area[keys[k]] += weights[k];
			found->light[keys[k]] += weights[k] * parts->luma[i];
		}
	}
}

/* The largest group, and of two as large the one met first. */
static guint16
largest (const Measure *found)
{
	guint16 key = found->order[0];

	for (gint k = 1; k < found->n; k++) {
		if (found->area[found->order[k]] > found->area[key])
			key = found->order[k];
	}
	return key;
}

/* The group a pixel belongs to more: that of its colour, or that of its grey. */
static inline guint16
main_key (const TareParts *parts, gint i)
{
	return parts->colour[i] >= 0.5 ? parts->with_colour[i] : parts->without[i];
}

/* Marks the pixels of the icon within two of its outside. */
static guint8 *
rim (const TareParts *parts, const guint8 *solid, const gint *shown, gint n_shown)
{
	static const gint around[12][2] = {
		{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 2, 0 }, { -2, 0 }, { 0, 2 }, { 0, -2 },
		{ 2, 2 }, { -2, 2 }, { 2, -2 }, { -2, -2 },
	};
	guint8 *near = g_malloc0 (parts->count);

	for (gint s = 0; s < n_shown; s++) {
		gint i = shown[s], x = i % parts->width, y = i / parts->width;

		for (gint k = 0; k < 12; k++) {
			gint nx = x + around[k][0], ny = y + around[k][1];

			if (nx < 0 || nx >= parts->width || ny < 0 || ny >= parts->height ||
			    !solid[ny * parts->width + nx]) {
				near[i] = 1;
				break;
			}
		}
	}
	return near;
}

/* Adds to @found the pixels of a group that are in a piece of it which does not reach the icon's outside, piece
 * after piece. */
static void
inside_of (const TareParts *parts, guint16 key, const guint8 *near, const gint *shown, gint n_shown, GArray *found)
{
	g_autofree guint8 *mine = g_malloc0 (parts->count);
	g_autoptr(GArray) piece = g_array_new (FALSE, FALSE, sizeof (gint));
	g_autoptr(GArray) queue = g_array_new (FALSE, FALSE, sizeof (gint));
	const gint width = parts->width, count = parts->count;

	for (gint s = 0; s < n_shown; s++) {
		if (main_key (parts, shown[s]) == key)
			mine[shown[s]] = 1;
	}
	for (gint s = 0; s < n_shown; s++) {
		gboolean reaches = FALSE;

		if (mine[shown[s]] != 1)
			continue;
		g_array_set_size (piece, 0);
		g_array_set_size (queue, 0);
		g_array_append_val (queue, shown[s]);
		mine[shown[s]] = 2;
		while (queue->len > 0) {
			gint j = g_array_index (queue, gint, queue->len - 1), x = j % width;
			gint next[4] = { j - width, j + width, x > 0 ? j - 1 : -1, x < width - 1 ? j + 1 : -1 };

			g_array_set_size (queue, queue->len - 1);
			g_array_append_val (piece, j);
			reaches = reaches || near[j];
			for (gint k = 0; k < 4; k++) {
				if (next[k] >= 0 && next[k] < count && mine[next[k]] == 1) {
					mine[next[k]] = 2;
					g_array_append_val (queue, next[k]);
				}
			}
		}
		if (!reaches)
			g_array_append_vals (found, piece->data, piece->len);
	}
}

static guint8 *
marked (const TareParts *parts, const GArray *pixels)
{
	guint8 *over = g_malloc0 (parts->count);

	for (guint k = 0; k < pixels->len; k++)
		over[g_array_index (pixels, gint, k)] = 1;
	return over;
}

/* How much of an icon of one colour is shading pressed into it: the pixels that are lighter or darker than
 * those around them. */
static gdouble
shading_in (const TareParts *parts, guint16 body, const guint8 *solid, const gint *shown, gint n_shown)
{
	const gint width = parts->width, height = parts->height, across = width + 1, reach = 6;
	g_autofree gdouble *sums = g_new0 (gdouble, (gsize) across * (height + 1));
	g_autofree gint *counts = g_new0 (gint, (gsize) across * (height + 1));
	gdouble lines = 0;

	for (gint y = 0; y < height; y++) {
		gdouble row_sum = 0;
		gint row_count = 0;

		for (gint x = 0; x < width; x++) {
			gint i = y * width + x;

			if (solid[i]) {
				row_sum += parts->luma[i];
				row_count++;
			}
			sums[(y + 1) * across + x + 1] = sums[y * across + x + 1] + row_sum;
			counts[(y + 1) * across + x + 1] = counts[y * across + x + 1] + row_count;
		}
	}
	for (gint s = 0; s < n_shown; s++) {
		gint i = shown[s], x = i % width, y = i / width;
		gint x0 = MAX (0, x - reach), x1 = MIN (width, x + reach + 1);
		gint y0 = MAX (0, y - reach), y1 = MIN (height, y + reach + 1);
		gint number;
		gdouble around, lift, t;

		if (parts->with_colour[i] != body && parts->without[i] != body)
			continue;
		number = counts[y1 * across + x1] - counts[y0 * across + x1] - counts[y1 * across + x0] +
			 counts[y0 * across + x0];
		around = (sums[y1 * across + x1] - sums[y0 * across + x1] - sums[y1 * across + x0] +
			  sums[y0 * across + x0]) / MAX (1, number);
		lift = parts->luma[i] - around;
		t = clamp01 ((fabs (lift) - 0.025) / 0.045);
		lines += t * t * (3 - 2 * t);
	}
	return lines;
}

static const gchar *
role_name (const Role *role)
{
	switch (role->kind) {
	case ROLE_BODY:
		return "body";
	case ROLE_ACCENT:
		return "accent";
	case ROLE_SHADE:
		return "shade";
	case ROLE_DARK:
		return "dark";
	default:
		return "light";
	}
}

/**
 * tare_parts_new:
 * @pixels: the icon, each pixel as red, green, blue and alpha, the colours not multiplied by the alpha
 * @width: how many pixels across
 * @height: how many rows
 * @stride: how many bytes from one row to the next
 *
 * Sorts an icon into its parts, and decides what each becomes: Tare's graphite, the accent, or a grey.
 *
 * Returns: (transfer full) (nullable): the parts, or %NULL for an icon that shows nothing
 */
TareParts *
tare_parts_new (const guint8 *pixels, gint width, gint height, gint stride)
{
	g_autoptr(TareParts) parts = g_new0 (TareParts, 1);
	const gint count = width * height;
	g_autofree gint *shown = g_new (gint, MAX (1, count));
	g_autofree guint8 *solid = g_malloc0 (MAX (1, count));
	g_autofree guint8 *hue = g_malloc0 (MAX (1, count));
	g_autofree guint8 *near = NULL;
	g_autoptr(GString) report = g_string_new (NULL);
	gchar number[G_ASCII_DTOSTR_BUF_SIZE];
	gdouble hues[HUES] = { 0 }, lumas[LUMAS] = { 0 }, bands[LUMAS] = { 0 }, whole = 0;
	gint hue_group[HUES], luma_group[LUMAS], band_group[LUMAS];
	gint n_shown = 0, top = height, bottom = 0;
	Measure found;
	guint16 one, body;
	guint16 shades[KEYS], other_hues[KEYS], neutrals[KEYS], large[KEYS], sorted[KEYS];
	gint n_shades = 0, n_other_hues = 0, n_neutrals = 0, n_large = 0, n_sorted = 0;
	gboolean accent[KEYS] = { FALSE }, any_accent = FALSE, is_large[KEYS] = { FALSE };
	const gchar *chosen = NULL;

	g_return_val_if_fail (pixels != NULL && width > 0 && height > 0 && stride >= width * 4, NULL);

	parts->width = width;
	parts->height = height;
	parts->count = count;
	parts->alpha = g_malloc (count);
	parts->luma = g_new (gdouble, count);
	parts->colour = g_new (gdouble, count);
	parts->with_colour = g_new (guint16, count);
	parts->without = g_new (guint16, count);

	/* Every pixel: how bright it is, how much of a colour it is (none for a grey), and its step of hue. */
	for (gint y = 0; y < height; y++) {
		const guint8 *row = pixels + (gsize) y * stride;

		for (gint x = 0; x < width; x++) {
			gint i = y * width + x;
			gdouble r = row[4 * x] / 255.0, g = row[4 * x + 1] / 255.0, b = row[4 * x + 2] / 255.0;
			gdouble spread = MAX (r, MAX (g, b)) - MIN (r, MIN (g, b));
			gdouble t = clamp01 ((spread - 0.08) / 0.14);

			parts->alpha[i] = row[4 * x + 3];
			parts->luma[i] = 0.299 * r + 0.587 * g + 0.114 * b;
			parts->colour[i] = t * t * (3 - 2 * t);
			hue[i] = hue_step (r, g, b);
			if (parts->alpha[i] >= 128) {
				solid[i] = 1;
				shown[n_shown++] = i;
				top = MIN (top, y);
				bottom = MAX (bottom, y);
			}
		}
	}
	if (n_shown == 0)
		return NULL;
	parts->top = top;
	parts->tall = MAX (1, bottom - top);

	/* The groups: of hue among what has colour, of brightness among what has none. */
	for (gint s = 0; s < n_shown; s++) {
		gint i = shown[s];

		hues[hue[i]] += parts->colour[i];
		lumas[luma_step (parts->luma[i])] += 1 - parts->colour[i];
	}
	groups_of (hues, HUES, TRUE, hue_group);
	groups_of (lumas, LUMAS, FALSE, luma_group);
	for (gint i = 0; i < count; i++) {
		parts->with_colour[i] = KEY (0, hue_group[hue[i]], 0);
		parts->without[i] = KEY (1, luma_group[luma_step (parts->luma[i])], 0);
	}
	measure (parts, shown, n_shown, &found);
	for (gint k = 0; k < found.n; k++)
		whole += found.area[found.order[k]];

	/* The largest group may be one colour in a few flat shades. Each shade is then a group of its own. */
	one = largest (&found);
	for (gint s = 0; s < n_shown; s++) {
		gint i = shown[s];

		if (KEY_IS_HUE (one) && parts->with_colour[i] == one)
			bands[luma_step (parts->luma[i])] += parts->colour[i];
		else if (!KEY_IS_HUE (one) && parts->without[i] == one)
			bands[luma_step (parts->luma[i])] += 1 - parts->colour[i];
	}
	if (groups_of (bands, LUMAS, FALSE, band_group) > 1) {
		for (gint i = 0; i < count; i++) {
			guint16 *key = KEY_IS_HUE (one) ? &parts->with_colour[i] : &parts->without[i];

			if (*key == one)
				*key = KEY (one >> 8, KEY_NUMBER (one), 1 + band_group[luma_step (parts->luma[i])]);
		}
		measure (parts, shown, n_shown, &found);
	}
	body = largest (&found);
	for (gint k = 0; k < found.n; k++) {
		guint16 key = found.order[k];

		parts->known[key] = TRUE;
		parts->mean[key] = found.light[key] / found.area[key];
	}

	/* The parts: every group beside the body that is more than a detail. */
	for (gint k = 0; k < found.n; k++) {
		guint16 key = found.order[k];

		if (key == body || found.area[key] < PART * whole)
			continue;
		if (SAME_COLOUR (key, body))
			shades[n_shades++] = key;
		else if (KEY_IS_HUE (key))
			other_hues[n_other_hues++] = key;
		else
			neutrals[n_neutrals++] = key;
	}

	if (n_other_hues > 0) {
		/* A little colour beside the body is all the accent's; among several large parts, the smallest is. */
		gdouble sum = 0;
		guint16 smallest = other_hues[0];

		chosen = "another colour";
		any_accent = TRUE;
		for (gint k = 0; k < n_other_hues; k++) {
			sum += found.area[other_hues[k]];
			if (found.area[other_hues[k]] < found.area[smallest])
				smallest = other_hues[k];
		}
		if (sum <= 0.25 * whole) {
			for (gint k = 0; k < n_other_hues; k++)
				accent[other_hues[k]] = TRUE;
		} else {
			accent[smallest] = TRUE;
		}
	}
	if (!any_accent) {
		/* A small, lighter shade of the body's own colour, where it is inside the icon: the picture on a
		 * page. Where it reaches the outside it is the body's own shading, and stays graphite. And where a
		 * white or a grey is much the larger part, that is the picture, not this. */
		g_autoptr(GArray) inside = g_array_new (FALSE, FALSE, sizeof (gint));
		gboolean any_small = FALSE;
		gdouble rival = 0;

		for (gint k = 0; k < n_shades; k++) {
			if (parts->mean[shades[k]] > parts->mean[body] && found.area[shades[k]] <= 0.15 * whole) {
				if (near == NULL)
					near = rim (parts, solid, shown, n_shown);
				any_small = TRUE;
				inside_of (parts, shades[k], near, shown, n_shown, inside);
			}
		}
		for (gint k = 0; k < n_neutrals; k++)
			rival = MAX (rival, found.area[neutrals[k]]);
		if (any_small && inside->len >= 0.01 * whole && rival < 3.0 * inside->len) {
			gdouble sum = 0;

			chosen = "a lighter shade of the body, inside it";
			for (guint k = 0; k < inside->len; k++)
				sum += parts->luma[g_array_index (inside, gint, k)];
			parts->over_mean = sum / inside->len;
			parts->over = marked (parts, inside);
		}
	}
	if (!any_accent && parts->over == NULL) {
		/* Of the blacks, greys and whites, the one that stands out most from the body. But a group that goes
		 * around the icon is its frame, not a part of the picture: only what it has inside the icon, such
		 * as handles, takes the accent, and failing that a detail of colour does, however small. */
		for (gint k = 0; k < n_neutrals; k++) {
			gdouble apart = fabs (parts->mean[neutrals[k]] - parts->mean[body]);
			gint at;

			for (at = n_sorted; at > 0 && fabs (parts->mean[sorted[at - 1]] - parts->mean[body]) < apart; at--)
				sorted[at] = sorted[at - 1];
			sorted[at] = neutrals[k];
			n_sorted++;
		}
		for (gint k = 0; k < n_sorted; k++) {
			g_autoptr(GArray) inside = g_array_new (FALSE, FALSE, sizeof (gint));
			guint16 key = sorted[k];
			gint edge = 0, of_key = 0;
			gboolean details = FALSE;

			if (near == NULL)
				near = rim (parts, solid, shown, n_shown);
			for (gint s = 0; s < n_shown; s++) {
				if (near[shown[s]]) {
					edge++;
					of_key += main_key (parts, shown[s]) == key;
				}
			}
			if (of_key < 0.5 * edge) {
				accent[key] = any_accent = TRUE;
				chosen = "the grey that stands out";
				break;
			}
			inside_of (parts, key, near, shown, n_shown, inside);
			if (inside->len >= 0.003 * whole) {
				parts->over = marked (parts, inside);
				parts->over_mean = parts->mean[key];
				chosen = "what the frame has inside";
				break;
			}
			for (gint o = 0; o < found.n; o++) {
				guint16 other = found.order[o];

				if (KEY_IS_HUE (other) && !SAME_COLOUR (other, body) && found.area[other] >= 0.001 * whole)
					accent[other] = details = TRUE;
			}
			if (details) {
				any_accent = TRUE;
				chosen = "a detail of colour";
				break;
			}
		}
	}
	if (!any_accent && parts->over == NULL) {
		/* The lightest of the body's shades, whatever its size, as long as it is not most of the icon. */
		gboolean any = FALSE;
		guint16 lightest = 0;

		for (gint k = 0; k < n_shades; k++) {
			if (!(parts->mean[shades[k]] > parts->mean[body] && found.area[shades[k]] <= 0.6 * whole))
				continue;
			if (!any || parts->mean[shades[k]] > parts->mean[lightest])
				lightest = shades[k];
			any = TRUE;
		}
		if (any) {
			accent[lightest] = any_accent = TRUE;
			chosen = "the lightest shade of the body";
		}
	}
	if (!any_accent && parts->over == NULL) {
		if (shading_in (parts, body, solid, shown, n_shown) >= 0.01 * whole) {
			/* Tracing the shading in the accent leaves thin lines that say nothing. */
			accent[body] = any_accent = parts->on_tile = TRUE;
			chosen = "all of it, as a sign on a tile";
		} else if (KEY_IS_HUE (body)) {
			/* one flat colour and nothing else, as a tint would */
			accent[body] = any_accent = TRUE;
			chosen = "all of it";
		}
	}

	/* Large parts of other colours, side by side with the body, as the three sectors of a ring are: the
	 * darkest first. */
	for (gint k = 0; k < found.n; k++) {
		guint16 key = found.order[k];
		gint at;

		if (key == body || accent[key] || !KEY_IS_HUE (key) || SAME_COLOUR (key, body) ||
		    found.area[key] < 0.15 * whole)
			continue;
		for (at = n_large; at > 0 && parts->mean[large[at - 1]] > parts->mean[key]; at--)
			large[at] = large[at - 1];
		large[at] = key;
		n_large++;
		is_large[key] = TRUE;
	}

	/* What every group becomes: the body, the accent, or a grey. */
	for (gint k = 0; k < found.n; k++) {
		guint16 key = found.order[k];
		Role *role = &parts->role[key];
		gdouble mean = parts->mean[key], of_body = parts->mean[body];

		if (accent[key]) {
			role->kind = ROLE_ACCENT;
		} else if (key == body) {
			role->kind = ROLE_BODY;
		} else if (SAME_COLOUR (key, body)) {
			/* A shade of the body's own colour stays a shade of its graphite. */
			role->kind = ROLE_SHADE;
			role->value = MIN (0.22, MAX (-0.18, (mean - of_body) * 0.6));
		} else if (n_large > 1 && is_large[key]) {
			/* Two or more are greys a clear step apart over a darker body, so three colours side by side
			 * stay three tones: dark, middle and light. */
			gint index = 0;

			while (large[index] != key)
				index++;
			role->kind = ROLE_LIGHT;
			role->value = MIN (0.84, 0.45 + 0.17 * index);
		} else if (mean > of_body) {
			gdouble lighter = (mean - of_body) / MAX (0.01, 1 - of_body);

			/* A large part stays a middle grey; only a small one may be as light as white. */
			role->kind = ROLE_LIGHT;
			role->value = found.area[key] >= 0.15 * whole ? 0.58 : 0.52 + 0.44 * pow (lighter, 1.5);
		} else if (of_body > 0.6) {
			/* A light body goes dark, so what was darker than it goes light: it must still show. */
			role->kind = ROLE_LIGHT;
			role->value = 0.52 + 0.44 * pow ((of_body - mean) / of_body, 1.5);
		} else {
			role->kind = ROLE_DARK;
			role->value = (of_body - mean) / MAX (0.01, of_body);
		}
	}

	/* A body that was black or nearly so stays the darker of Tare's graphites: a terminal's screen stays dark. */
	memcpy (parts->tile_top, TILE_TOP, sizeof TILE_TOP);
	memcpy (parts->tile_bottom, TILE_BOTTOM, sizeof TILE_BOTTOM);
	if (!KEY_IS_HUE (body) && parts->mean[body] < 0.22) {
		memcpy (parts->tile_top, DARK_TOP, sizeof DARK_TOP);
		memcpy (parts->tile_bottom, DARK_BOTTOM, sizeof DARK_BOTTOM);
	} else if (n_large > 1) {
		/* the dark one of three tones */
		memcpy (parts->tile_top, DARK_TOP, sizeof DARK_TOP);
		memcpy (parts->tile_bottom, THREE_BOTTOM, sizeof THREE_BOTTOM);
	}

	/* What was found, for the log: the groups from the largest down, and what took the accent. */
	n_sorted = 0;
	for (gint k = 0; k < found.n; k++) {
		guint16 key = found.order[k];
		gint at;

		if (found.area[key] < 0.01 * whole)
			continue;
		for (at = n_sorted; at > 0 && found.area[sorted[at - 1]] < found.area[key]; at--)
			sorted[at] = sorted[at - 1];
		sorted[at] = key;
		n_sorted++;
	}
	for (gint k = 0; k < n_sorted; k++) {
		guint16 key = sorted[k];

		g_string_append_printf (report, "%s%s%d", k > 0 ? ", " : "", KEY_IS_HUE (key) ? "hue" : "grey",
					KEY_NUMBER (key));
		if (KEY_SHADE (key) != 0)
			g_string_append_printf (report, ".%d", KEY_SHADE (key));
		g_string_append_printf (report, " %.0f%% %s", 100 * found.area[key] / whole, role_name (&parts->role[key]));
	}
	/* Written with a point whatever the language, which printf would not do. */
	g_string_append_printf (report, "; accent: %s; body as light as %s", chosen != NULL ? chosen : "none",
				g_ascii_formatd (number, sizeof number, "%.2f", parts->mean[body]));
	parts->report = g_string_free (g_steal_pointer (&report), FALSE);

	return g_steal_pointer (&parts);
}

/* The accent, lighter or darker by @change. */
static void
brass (const TareShades *shades, gdouble change, gdouble *out)
{
	gdouble t = clamp01 (0.5 + change * 1.5);
	gdouble dark[3] = { shades->dark[0], shades->dark[1], shades->dark[2] };
	gdouble base[3] = { shades->base[0], shades->base[1], shades->base[2] };
	gdouble light[3] = { shades->light[0], shades->light[1], shades->light[2] };

	if (t < 0.5)
		lerp (dark, base, t * 2, out);
	else
		lerp (base, light, t * 2 - 1, out);
}

/* The colour of a pixel as bright as @bright in row @y, as one of the group @key. */
static void
paint_as (const TareParts *parts, const TareShades *shades, guint16 key, gdouble bright, gint y, gdouble *out)
{
	static const Role other = { ROLE_LIGHT, 0.6 };
	const Role *role = parts->known[key] ? &parts->role[key] : &other;
	gdouble change = bright - (parts->known[key] ? parts->mean[key] : bright);
	gdouble tile[3], shade[3];

	lerp (parts->tile_top, parts->tile_bottom, clamp01 ((gdouble) (y - parts->top) / parts->tall), tile);
	switch (role->kind) {
	case ROLE_BODY:
		for (gint i = 0; i < 3; i++)
			out[i] = tile[i] + 255 * change * 0.5;
		break;
	case ROLE_ACCENT:
		brass (shades, change, out);
		break;
	case ROLE_SHADE:
		for (gint i = 0; i < 3; i++)
			out[i] = tile[i] + 255 * (role->value + change * 0.5);
		break;
	case ROLE_DARK:
		/* Darker than the body where it is, so a dark part of a shaded body does not stand off it. */
		lerp (tile, GREYS[0].colour, 0.40 + 0.35 * role->value, shade);
		for (gint i = 0; i < 3; i++)
			out[i] = shade[i] + 255 * change * 0.5;
		break;
	default:
		grey (role->value + change * 0.5, out);
		break;
	}
}

/**
 * tare_parts_paint:
 * @parts: an icon's parts
 * @shades: the accent's three shades
 * @pixels: (out): where to paint, as wide and as tall as the icon
 * @stride: how many bytes from one row to the next
 *
 * Paints the icon in Tare's graphite and one accent. A pixel keeps its alpha, and one that showed nothing stays
 * empty.
 */
void
tare_parts_paint (const TareParts *parts, const TareShades *shades, guint8 *pixels, gint stride)
{
	g_return_if_fail (parts != NULL && shades != NULL && pixels != NULL);

	for (gint y = 0; y < parts->height; y++) {
		guint8 *row = pixels + (gsize) y * stride;

		for (gint x = 0; x < parts->width; x++) {
			gint i = y * parts->width + x;
			gdouble pixel[3];

			if (parts->alpha[i] == 0) {
				memset (row + 4 * x, 0, 4);
				continue;
			}
			if (parts->over != NULL && parts->over[i]) {
				brass (shades, parts->luma[i] - parts->over_mean, pixel);
			} else {
				gdouble t = parts->colour[i], first[3] = { 0, 0, 0 }, second[3] = { 0, 0, 0 };

				if (t > 0)
					paint_as (parts, shades, parts->with_colour[i], parts->luma[i], y, first);
				if (t < 1)
					paint_as (parts, shades, parts->without[i], parts->luma[i], y, second);
				for (gint c = 0; c < 3; c++)
					pixel[c] = first[c] * t + second[c] * (1 - t);
			}
			for (gint c = 0; c < 3; c++)
				row[4 * x + c] = (guint8) (MIN (255.0, MAX (0.0, pixel[c])) + 0.5);
			row[4 * x + 3] = parts->alpha[i];
		}
	}
}

/**
 * tare_parts_get_report:
 * @parts: an icon's parts
 *
 * Returns: what was found, for a log: the groups from the largest down with what each becomes, what took the
 *   accent, and how light the body was
 */
const gchar *
tare_parts_get_report (const TareParts *parts)
{
	g_return_val_if_fail (parts != NULL, NULL);
	return parts->report;
}

void
tare_parts_free (TareParts *parts)
{
	if (parts == NULL)
		return;
	g_free (parts->alpha);
	g_free (parts->luma);
	g_free (parts->colour);
	g_free (parts->with_colour);
	g_free (parts->without);
	g_free (parts->over);
	g_free (parts->report);
	g_free (parts);
}

/**
 * tare_parts_get_on_tile:
 * @parts: the parts of an icon
 *
 * Returns: whether the icon is a sign of one colour, to be shown on Tare's tile and not alone
 */
gboolean
tare_parts_get_on_tile (const TareParts *parts)
{
	g_return_val_if_fail (parts != NULL, FALSE);

	return parts->on_tile;
}
