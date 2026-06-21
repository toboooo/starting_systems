#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>
#include <unistd.h>

void print_all_variables() {
	char **env = environ;
	int env_len;
	for (env_len = 0; *env; ++env_len, ++env) {
		;
	}
	env = environ;
	std::sort(env, env + env_len, [](const char *s1, const char *s2) {
		return std::strcmp(s1, s2) < 0;
	});
	for (int i = 0; i < env_len; ++i) {
		int len = std::strlen(env[i]);
		int equal_pt = -1;
		for (int j = 0; j < len; ++j) {
			if (env[i][j] == '=') {
				equal_pt = j;
				break;
			}
		}
		std::cout.write(env[i], equal_pt);
		std::cout << '\t';
		std::cout.write(env[i] + equal_pt + 1, len - equal_pt - 1);
		std::cout << '\n';
	}
}

int main(int argc, char *argv[]) {
	if (argc == 1) {
		print_all_variables();
		return 0;
	}
	std::sort(argv + 1, argv + argc, [](const char *s1, const char *s2) {
		return std::strcmp(s1, s2) < 0;
	});
	std::vector<char*> missing_vars;
	int found = 0;
	for (int i = 1; i < argc; ++i) {
		const char *env_p = std::getenv(argv[i]);
		if (!env_p) {
			missing_vars.push_back(argv[i]);
		}
		else {
			std::cout << argv[i] << '\t' << env_p << '\n';
			++found;
		}
	}
	if (found == argc - 1) {
		return 0;
	}
	std::cout << "Missing " << argc - 1 - found << '/' << argc - 1
		<< " environment variables\n";
	for (int i = 0; i < missing_vars.size(); ++i) {
		std::cout << missing_vars[i] << '\n';
	}
	return 1;
}
