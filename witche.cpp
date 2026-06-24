#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/stat.h>

int main(int argc, char *argv[]) {
	bool show_all = false;
	char *arg;
	if (argc == 3 && std::strcmp(argv[1], "-a") == 0) {
		show_all = true;
		arg = argv[2];
	}
	else if (argc != 2) {
		std::cerr << "Usage: witche [-a] <command>\n";
		return 1;
	}
	else {
		arg = argv[1];
	}
	char *path = std::getenv("PATH");
	if (path == NULL) {
		std::cerr << "Error: Could not get PATH environment variable\n";
		return 1;
	}
	std::string command_path;
	int start = 0;
	int end = 0;
	int arglen = std::strlen(arg);
	bool found = false;
	while (true) {
		for (; path[end] != ':' && path[end] != '\0'; ++end);
		int pthlen = end - start;
		command_path.reserve(pthlen + arglen + 2);
		std::copy(path + start, path + end, &command_path[0]);
		command_path[pthlen] = '/';
		std::copy(arg, arg + arglen, &command_path[pthlen+1]);
		command_path[pthlen+arglen+1] = '\0';
		struct stat sb;
		int check = stat(command_path.data(), &sb);
		if (check == 0) {
			found = true;
			std::cout << command_path.data() << '\n';
			if (!show_all) {
				break;
			}
		}
		if (path[end] == '\0') {
			break;
		}
		++end;
		start = end;
	}
	if (!found) {
		std::cerr << argv[1] << ": command not found\n";
		return 1;
	}
	return 0;
}
