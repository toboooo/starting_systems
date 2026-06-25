#include <cstring>
#include <iostream>
#include <unistd.h>

int main(int argc, char *argv[]) {
	if (argc < 2) {
		std::cerr << "Usage: syscallexec [-e ENV_VARS=values] cmd [args...]\n";
		return 1;
	}
	char **edited_env = environ;
	int i = 1;
	if (std::strcmp(argv[1], "-e") == 0) {
		++i;
		while (i < argc) {
			char *arg = argv[i];
			int eq_pt = 0;
			for (eq_pt = 0; arg[eq_pt] != '=' && arg[eq_pt] != '\0'; ++eq_pt);
			int env_i;
			for (env_i = 0; edited_env[env_i] != NULL; ++env_i) {
				if (std::strncmp(arg, edited_env[env_i], eq_pt) == 0) {
					edited_env[env_i] = arg;
					break;
				}
			}
			if (edited_env[env_i] == NULL) {
				break;
			}
			++i;
		}
	}
	if (i >= argc || std::strlen(argv[i]) == 0) {
		std::cerr << "Error: No command was provided\n";
		return 1;
	}
	else if (argv[i][0] != '/') {
		std::cerr << "Error: " << argv[i] << " is not an absolute path\n";
		return 1;
	}
	int check = execve(argv[i], argv + i, edited_env);
	if (check < 0) {
		std::cerr << "Error: Failed to call execve\n";
		return 1;
	}
	return 0;
}
