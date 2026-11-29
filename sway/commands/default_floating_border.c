#include "log.h"
#include "sway/commands.h"
#include "sway/config.h"
#include "sway/tree/container.h"

struct cmd_results *cmd_default_floating_border(int argc, char **argv) {
	struct cmd_results *error = parse_default_border(
			"default_floating_border", argc, argv,
			&config->floating_border, &config->floating_border_thickness);
	return error ? error : cmd_results_new(CMD_SUCCESS, NULL);
}
