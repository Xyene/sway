#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <strings.h>
#include "log.h"
#include "sway/commands.h"
#include "sway/config.h"
#include "sway/tree/container.h"

int border_width_from_long(long width) {
	// i3 stores border widths as an int, which can make them negative, and
	// then draws the window larger than its container. A border can't have
	// a negative size in sway, so use 0 instead.
	int truncated = width;
	return truncated < 0 ? 0 : truncated;
}

// i3 allows any number of 'px' after a width, with or without spaces
static bool only_px(const char *str) {
	for (; *str; str += 2) {
		if (strncasecmp(str, "px", 2) != 0) {
			return false;
		}
	}
	return true;
}

struct cmd_results *parse_default_border(const char *cmd, int argc,
		char **argv, enum sway_container_border *border, int *thickness) {
	struct cmd_results *error = NULL;
	if ((error = checkarg(argc, cmd, EXPECTED_AT_LEAST, 1))) {
		return error;
	}

	// The widths i3 uses for each style when none is given
	if (strcmp(argv[0], "none") == 0) {
		*border = B_NONE;
		*thickness = 0;
		return NULL;
	} else if (strcmp(argv[0], "1pixel") == 0) {
		*border = B_PIXEL;
		*thickness = 1;
		return NULL;
	}
	enum sway_container_border style;
	if (strcmp(argv[0], "normal") == 0) {
		style = B_NORMAL;
	} else if (strcmp(argv[0], "pixel") == 0) {
		style = B_PIXEL;
	} else {
		return cmd_results_new(CMD_INVALID, "Expected '%s <none|normal|"
				"pixel|1pixel>' or '%s <normal|pixel> <px>'", cmd, cmd);
	}
	if (argc == 1) {
		*border = style;
		*thickness = 2;
		return NULL;
	}

	char *end;
	errno = 0;
	long width = strtol(argv[1], &end, 10);
	bool valid = end != argv[1] && errno != ERANGE && only_px(end);
	for (int i = 2; valid && i < argc; i++) {
		valid = only_px(argv[i]);
	}
	if (!valid) {
		return cmd_results_new(CMD_INVALID,
				"Invalid border width '%s'", argv[1]);
	}
	*border = style;
	*thickness = border_width_from_long(width);
	return NULL;
}

struct cmd_results *cmd_default_border(int argc, char **argv) {
	struct cmd_results *error = parse_default_border("default_border",
			argc, argv, &config->border, &config->border_thickness);
	return error ? error : cmd_results_new(CMD_SUCCESS, NULL);
}
