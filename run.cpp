#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/stat.h>

std::string get_command_path(const char *command) {
	char *path = std::getenv("PATH");
	if (path == NULL) {
		std::cerr << "Error: Could not get PATH environment variable\n";
		return "";
	}
	std::string command_path;
	int start = 0;
	int end = 0;
	int cmdlen = std::strlen(command);
	while (true) {
		for (; path[end] != ':' && path[end] != '\0'; ++end);
		int pthlen = end - start;
		command_path.reserve(pthlen + cmdlen + 2);
		std::copy(path + start, path + end, &command_path[0]);
		command_path[pthlen] = '/';
		std::copy(command, command + cmdlen, &command_path[pthlen+1]);
		command_path[pthlen+cmdlen+1] = '\0';
		struct stat sb;
		int check = stat(command_path.data(), &sb);
		if (check == 0) {
			return command_path;
		}
		if (path[end] == '\0') {
			break;
		}
		++end;
		start = end;
	}
	std::cerr << command << ": command not found\n";
	return "";
}

int main(int argc, char *argv[]) {
	if (argc < 2) {
		std::cerr << "Usage: run [-e ENV_VARS=values] cmd [args...]\n";
		return 1;
	}
	char **edited_env = environ;
	int i = 1;
	// Edit environment variables if requested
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
	std::string command_path = get_command_path(argv[i]);
	if (std::strcmp(command_path.data(), "") == 0) {
		return 1;
	}
	argv[i] = &command_path[0];
	int check = execve(argv[i], argv + i, edited_env);
	if (check < 0) {
		std::cerr << "Error: Failed to call execve\n";
		return 1;
	}
	return 0;
}
