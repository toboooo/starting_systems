#include <algorithm>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>

bool cmpstrs(const char *s1, const char *s2) {
	while (*s1 && *s2 && *s1++ == *s2++);
	return *s1 == *s2 && *s1 == '\0';
}

bool buffer_extract(std::string &buf, int buflen, int offset, long &number) {
	static int n_bytes = 7;
	static int pos = 0;
	if (pos + buflen <= offset) {
		pos += buflen;
		return false;
	}
	int start_point = std::max(offset - pos, 0);
	for (int i = start_point; n_bytes >= 0 && i < buflen; ++i, --n_bytes) {
		number |= static_cast<long>(buf[i]) << (n_bytes * 8);
	}
	pos += buflen;
	return n_bytes < 0;
}

void print_extracted_bigendian(std::istream &input, int offset) {
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	long number = 0;
	bool found = false;
	do {
		input.read(&buf[0], read_size);
		found = buffer_extract(buf, input.gcount(), offset, number);
	} while (!input.eof() && !found);
	std::cout << "0x" << std::hex << number << " (" << std::dec << number
		<< ")\n";
}

int main(int argc, char *argv[]) {
	std::string filename;
	int offset = -1;
	std::function<void()> usage_exit = []() {
		std::cerr << "\nUsage: extract_bigendian -offset n [file]\n";
		std::exit(1);
	};
	if (argc < 3 || argc > 4) {
		usage_exit();
	}
	for (int i = 1; i < argc; ++i) {
		if (cmpstrs(argv[i], "-offset")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			try {
				offset = std::stoi(argv[i+1], nullptr, 0);
			}
			catch (std::exception &ex) {
				std::cerr << "Error: Failed to convert offset value\n";
				usage_exit();
			}
			++i;
		}
		else {
			if (filename == "") {
				filename = argv[i];
			}
			else {
				std::cerr << "Error: Can only use one file\n";
				usage_exit();
			}
		}
	}

	if (offset < 0) {
		std::cerr << "Error: Invalid offset value\n";
		usage_exit();
	}

	if (filename == "") {
		print_extracted_bigendian(std::cin, offset);
	}
	else {
		std::ifstream file(filename);
		if (!file.is_open()) {
			std::cerr << "Error: Could not open " << filename << '\n';
			std::exit(1);
		}
		print_extracted_bigendian(file, offset);
		file.close();
	}

	return 0;
}
