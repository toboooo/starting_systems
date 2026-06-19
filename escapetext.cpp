#include <fstream>
#include <iostream>
#include <string>

void print_buffer(std::string &buf, int len) {
	int offset = 0;
	int i;
	for (i = 0; i < len; ++i) {
		if (std::isprint(buf[i])) {
			continue;
		}
		std::cout.write(buf.data() + offset, i - offset);
		offset = i + 1;
		switch (buf[i]) {
		case '\n':
			std::cout << "\\n";
			break;
		case '\t':
			std::cout << "\\t";
			break;
		default:
			int x = static_cast<int>(buf[i]);
			std::cout << " 0x" << std::hex << x << ' ';
		}
	}
	if (offset < i) {
		std::cout.write(buf.data() + offset, i - offset);
	}
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		std::cerr << "Usage: escapetext <file>\n";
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
	while (file.read(&buf[0], read_size - 1)) {
		print_buffer(buf, file.gcount());
	}
	print_buffer(buf, file.gcount());
	std::cout << '\n';
	file.close();
	return 0;
}
