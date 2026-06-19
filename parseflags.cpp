#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

int main(int argc, char *argv[]) {
	std::unordered_map<std::string,std::string> flags;
	std::vector<std::string> positional;
	// flag loop
	int i;
	for (i = 1; i < argc; ++i) { 
		std::string arg = argv[i];
		if (arg.length() <= 1) {
			break;
		}
		if (arg == "--") {
			++i;
			break;
		}
		if (arg[0] != '-') {
			break;
		}
		int dash_end = arg[1] == '-' ? 2 : 1;
		bool equals_flag = false;
		for (int j = dash_end; j < arg.length(); ++j) {
			if (arg[j] == '=') {
				std::string key = arg.substr(dash_end, j - dash_end);
				if (flags.find(key) != flags.end()) {
					std::cerr << "Error: Flag " << key << " already set\n";
					std::exit(1);
				}
				flags.emplace(key, arg.substr(j + 1, arg.length() - j));
				equals_flag = true;
				break;
			}
		}
		if (equals_flag) {
			continue;
		}
		if (i + 1 >= argc) {
			std::cerr << "Error: No value for flag " << arg << '\n';
			std::exit(1);
		}
		std::string key = arg.substr(dash_end, arg.length() - dash_end);
		if (flags.find(key) != flags.end()) {
			std::cerr << "Error: Flag " << key << " already set\n";
			std::exit(1);
		}
		flags.emplace(key, argv[i+1]);
		++i;
	}
	// positional loop
	for (; i < argc; ++i) {
		positional.emplace_back(argv[i]);
	}

	for (const std::pair<std::string,std::string> &flag_value : flags) {
		std::cout << "flag " << flag_value.first << '=' << flag_value.second
			<< '\n';
	}
	for (int i = 0; i < positional.size(); ++i) {
		std::cout << "positional " << i << '=' << positional[i] << '\n';
	}

	return 0;
}
