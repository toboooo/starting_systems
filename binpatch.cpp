#include <fstream>
#include <ios>
#include <iostream>
#include <string>

void print_replace_buffer(const std::string &buf, const std::string &replace,
int &position, int offset, int n_read) {
	if (n_read + position < offset || position > offset + replace.length()) {
		std::cout.write(buf.data(), n_read);
		position += n_read;
	}
	else {
		int i = 0;
		while (i < n_read && position < offset) {
			++i;
			++position;
		}
		if (position == offset) {
			std::cout.write(buf.data(), i);
			std::cout.write(replace.data(), replace.length());
		}
		while (i < n_read && position < offset + replace.length()) {
			++i;
			++position;
		}
		if (position == offset + replace.length()) {
			std::cout.write(buf.data() + i, n_read - i);
			position += n_read - i;
		}
	}
}

int main(int argc, char *argv[]) {
	if (argc != 4) {
		std::cerr << "Usage: binpatch <file> <offset> <replacement>\n";
		return 1;
	}
	std::ifstream file(argv[1], std::ios_base::binary);
	if (!file.is_open()) {
		std::cerr << "Error: Could not open " << argv[1] << '\n';
		return 1;
	}
	int offset = std::atoi(argv[2]);
	if (offset < 0) {
		std::cerr << "Error: Invalid offset.\n";
		file.close();
		return 1;
	}
	std::string replace(argv[3]);

	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	int position = 0;
	while (file.read(&buf[0], read_size)) {
		int n_read = file.gcount();
		print_replace_buffer(buf, replace, position, offset, n_read);
	}
	int n_read = file.gcount();
	print_replace_buffer(buf, replace, position, offset, n_read);

	file.close();
	return 0;
}
