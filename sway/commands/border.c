#include <errno.h>
#include <stdlib.h>
#include "log.h"
#include "sway/commands.h"
#include "sway/config.h"
#include "sway/input/cursor.h"
#include "sway/input/input-manager.h"
#include "sway/tree/arrange.h"
#include "sway/tree/container.h"
#include "sway/tree/view.h"

// A couple of things here:
// - view->border should never be B_CSD when the view is tiled, even when CSD is
//   in use (we set using_csd instead and render a sway border).
// - view->saved_border should be the last applied border when switching to CSD.
// - view->using_csd should always reflect whether CSD is applied or not.
static void set_border(struct sway_container *con,
		enum sway_container_border new_border) {
	if (con->view) {
		if (con->view->using_csd && new_border != B_CSD) {
			view_set_csd_from_server(con->view, false);
		} else if (!con->view->using_csd && new_border == B_CSD) {
			view_set_csd_from_server(con->view, true);
			con->saved_border = con->pending.border;
		}
	}
	if (new_border != B_CSD || container_is_floating(con)) {
		con->pending.border = new_border;
	}
	if (con->view) {
		con->view->using_csd = new_border == B_CSD;
	}
}

static void border_toggle(struct sway_container *con) {
	if (con->view && con->view->using_csd) {
		set_border(con, B_NONE);
		return;
	}
	switch (con->pending.border) {
	case B_NONE:
		set_border(con, B_PIXEL);
		break;
	case B_PIXEL:
		set_border(con, B_NORMAL);
		break;
	case B_NORMAL:
		if (con->view && con->view->xdg_decoration) {
			set_border(con, B_CSD);
		} else {
			set_border(con, B_NONE);
		}
		break;
	case B_CSD:
		// view->using_csd should be true so it would have returned above
		sway_assert(false, "Unreachable");
		break;
	}
}

static int default_border_thickness(struct sway_container *con) {
	enum sway_container_border border = con->pending.border;
	if (border == B_NONE) {
		return 0;
	}
	bool floating = container_is_floating_or_child(con);
	if (floating && border == config->floating_border) {
		return config->floating_border_thickness;
	}
	if (!floating && border == config->border) {
		return config->border_thickness;
	}
	return border == B_NORMAL ? 2 : 1;
}

struct cmd_results *cmd_border(int argc, char **argv) {
	struct cmd_results *error = NULL;
	if ((error = checkarg(argc, "border", EXPECTED_AT_LEAST, 1))) {
		return error;
	}

	struct sway_container *container = config->handler_context.container;
	if (!container || !container->view) {
		return cmd_results_new(CMD_INVALID, "Only views can have borders");
	}
	struct sway_view *view = container->view;

	int thickness = -1;
	if (argc == 2) {
		char *end;
		errno = 0;
		long width = strtol(argv[1], &end, 10);
		if (end == argv[1] || errno == ERANGE) {
			return cmd_results_new(CMD_INVALID,
					"Invalid border width '%s'", argv[1]);
		}
		// A negative width selects the default width
		thickness = width < 0 ? -1 : border_width_from_long(width);
	}

	if (strcmp(argv[0], "none") == 0) {
		set_border(container, B_NONE);
	} else if (strcmp(argv[0], "normal") == 0) {
		set_border(container, B_NORMAL);
	} else if (strcmp(argv[0], "pixel") == 0) {
		set_border(container, B_PIXEL);
	} else if (strcmp(argv[0], "1pixel") == 0) {
		set_border(container, B_PIXEL);
		thickness = 1;
	} else if (strcmp(argv[0], "csd") == 0) {
		if (!view->xdg_decoration) {
			return cmd_results_new(CMD_INVALID,
					"This window doesn't support client side decorations");
		}
		set_border(container, B_CSD);
	} else if (strcmp(argv[0], "toggle") == 0) {
		border_toggle(container);
	} else {
		return cmd_results_new(CMD_INVALID,
				"Expected 'border <none|normal|pixel|csd|toggle>' "
				"or 'border pixel <px>'");
	}
	// As in i3, leaving out the width is the same as giving a negative one,
	// and no border has no width. i3 has no CSD, so keep the width for it
	// unless one is given.
	if (view->using_csd) {
		if (thickness >= 0) {
			container->pending.border_thickness = thickness;
		}
	} else if (container->pending.border == B_NONE) {
		container->pending.border_thickness = 0;
	} else {
		container->pending.border_thickness = thickness < 0 ?
			default_border_thickness(container) : thickness;
	}

	if (container_is_floating(container)) {
		container_set_geometry_from_content(container);
	}

	arrange_container(container);

	return cmd_results_new(CMD_SUCCESS, NULL);
}
