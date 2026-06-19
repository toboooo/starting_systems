#include <fstream>
#include <iostream>
#include <string>

void print_buffer_linenums(std::string &buf, int &line, int len) {
	int offset = 0;
	int i;
	for (i = 0; i < len; ++i) {
		if (buf[i] == '\n') {
			std::cout.write(buf.data() + offset, i - offset);
			std::cout << '\n' << ++line << ' ';
			offset = i + 1;
		}
	}
	if (offset < i) {
		std::cout.write(buf.data() + offset, i - offset);
	}
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		std::cerr << "Usage: numberlines <file>\n";
		return 1;
	}
	std::ifstream file(argv[1]);
	if (!file.is_open()) {
		std::cerr << "Error: Could not open " << argv[1] << '\n';
		return 1;
	}
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	int line = 1;
	std::cout << line << ' ';
	while (file.read(&buf[0], read_size - 1)) {
		int len = file.gcount();
		int reached_end = static_cast<int>(file.peek() == EOF);
		print_buffer_linenums(buf, line, len - reached_end);
	}
	int len = file.gcount();
	if (buf[len-1] == '\n') {
		// Subtract 1 to ignore last newline at end of file
		print_buffer_linenums(buf, line, len - 1);
	}
	else {
		print_buffer_linenums(buf, line, len);
	}
	std::cout << '\n';
	file.close();
	return 0;
}
