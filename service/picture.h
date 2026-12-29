/* picture.h: an icon file as pixels, and pixels as one of Tare's icons.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <glib.h>

#include "recolour.h"

G_BEGIN_DECLS

/* The side, in pixels, an icon is drawn at and written at. */
#define TARE_PICTURE_SIZE 256

guint8		*tare_picture_read	(const gchar		*path,
					 gint			*width,
					 gint			*height,
					 GError			**error);
gboolean	 tare_picture_write	(const guint8		*pixels,
					 gint			 width,
					 gint			 height,
					 gboolean		 on_tile,
					 const gchar		*path,
					 GError			**error);
/* One of the theme's accents: its name, such as `blue`, and its shades. */
typedef struct {
	gchar		*name;
	TareShades	 shades;
} TareAccent;

GPtrArray	*tare_accents_load	(const gchar		*path,
					 GError			**error);
gboolean	 tare_shades_load	(const gchar		*path,
					 const gchar		*accent,
					 TareShades		*shades,
					 GError			**error);

G_END_DECLS
