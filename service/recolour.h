/* recolour.h: an app's own icon in Tare's colours, by its parts.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <glib.h>

G_BEGIN_DECLS

/* Which rules the icons are made by. A new number here makes every icon again, which a change to
 * how they look needs. */
#define TARE_RECOLOUR_RULES "1"

/* The three shades of an accent, each as red, green and blue. */
typedef struct {
	guint8 dark[3];
	guint8 base[3];
	guint8 light[3];
} TareShades;

typedef struct _TareParts TareParts;

TareParts	*tare_parts_new		(const guint8		*pixels,
					 gint			 width,
					 gint			 height,
					 gint			 stride);
void		 tare_parts_paint	(const TareParts	*parts,
					 const TareShades	*shades,
					 guint8			*pixels,
					 gint			 stride);
const gchar	*tare_parts_get_report	(const TareParts	*parts);
gboolean	 tare_parts_get_on_tile	(const TareParts	*parts);
void		 tare_parts_free	(TareParts		*parts);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (TareParts, tare_parts_free)

G_END_DECLS
