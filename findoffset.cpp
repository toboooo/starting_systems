#include <fstream>
#include <iostream>
#include <string>

void search_string(const std::string &b, const std::string &pattern,
int count) {
	for (int i = 0; i < b.length() - pattern.length(); ++i) {
		int j;
		for (j = 0; j < pattern.length(); ++j) {
			if (b[i+j] != pattern[j]) {
				break;
			}
		}
		if (j == pattern.length()) {
			--count;
			if (count <= 0) {
				std::cout << i << '\n';
				return;
			}
		}
	}
}

void search_string_reverse(const std::string &b, const std::string &pattern,
int count) {
	for (int i = b.length() - pattern.length() - 1; i >= 0; --i) {
		int j;
		for (j = 0; j < pattern.length(); ++j) {
			if (b[i+j] != pattern[j]) {
				break;
			}
		}
		if (j == pattern.length()) {
			++count;
			if (count >= 0) {
				std::cout << i << '\n';
				return;
			}
		}
	}
}

int main(int argc, char *argv[]) {
	if (argc != 3 && argc != 4) {
		std::cerr << "Usage: findoffset <filename> <string> [occurrence]\n";
		return 1;
	}
	const char *filepath = argv[1];
	const std::string pattern(argv[2]);
	int count = 0;
	if (argc == 4) {
		count = std::atoi(argv[3]);
	}

	std::ifstream file(filepath);
	if (!file.is_open()) {
		std::cerr << "Error: Could not open " << filepath << '\n';
		return 0;
	}
	std::string b;
	std::string buf(1024, '\0');
	while (file.read(&buf[0], 1024)) {
		b.append(buf, 0, file.gcount());
	}
	b.append(buf, 0, file.gcount());
	file.close();

	if (count >= 0) {
		search_string(b, pattern, count);
	}
	else {
		search_string_reverse(b, pattern, count);
	}

	return 0;
}
