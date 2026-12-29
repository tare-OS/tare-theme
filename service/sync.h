/* sync.h: the icons of a person's apps, kept in their icon theme.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <glib.h>

G_BEGIN_DECLS

/* What one run did, each counted in apps. */
typedef struct {
	gint made;
	gint kept;
	gint removed;
	gint failed;
} TareSyncResult;

gboolean	 tare_sync_run		(const gchar		*shades_file,
					 TareSyncResult		*result,
					 GError			**error);
gboolean	 tare_sync_remove	(GError			**error);

G_END_DECLS
