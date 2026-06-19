#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <string>

int hexd_to_val(char d) {
	if (d >= '0' && d <= '9') {
		return static_cast<int>(d) - '0';
	}
	else if (d >= 'a' && d <= 'f') {
		return static_cast<int>(d) - 'a' + 10;
	}
	else if (d >= 'A' && d <= 'F') {
		return static_cast<int>(d) - 'A' + 10;
	}
	return 0;
}

void scan_buffer_unhexdump(std::string &buf, int buflen, std::string &output) {
	// These static variables are going to preserve their state across function
	// calls which makes handling the buffered input far, far easier
	static char curr_value = 0;
	static char digit_count = 0;
	static bool in_pipe_region = false;
	int o = 0;
	for (int i = 0; i < buflen; ++i) {
		if (buf[i] == '|') {
			in_pipe_region = true;
		}
		else if (buf[i] == '\n') {
			in_pipe_region = false;
		}
		if (in_pipe_region) {
			continue;
		}
		if (std::isspace(buf[i])) {
			if (digit_count == 2) {
				output[o++] = curr_value;
			}
			curr_value = 0;
			digit_count = 0;
		}
		else if (std::isxdigit(buf[i])) {
			curr_value <<= 4;
			curr_value += hexd_to_val(buf[i]);
			++digit_count;
		}
	}
	std::cout.write(output.data(), o);
}

void print_unhexdump(std::istream &input) {
	constexpr int read_size = 1024;
	std::string buf;
	std::string output;
	buf.reserve(read_size);
	output.reserve(read_size / 2);
	while (input.read(&buf[0], read_size)) {
		scan_buffer_unhexdump(buf, input.gcount(), output);
	}
	scan_buffer_unhexdump(buf, input.gcount(), output);
}

int main(int argc, char *argv[]) {
	std::ifstream file;
	switch (argc) {
	case 1:
		print_unhexdump(std::cin);
		break;
	case 2:
		file.open(argv[1]);
		if (!file.is_open()) {
			std::cerr << "Error: Could not open " << argv[1] << '\n';
			std::exit(1);
		}
		print_unhexdump(file);
		file.close();
		break;
	default:
		std::cerr << "Usage: unhexdump [file]\n";
		std::exit(1);
	}

	return 0;
}
