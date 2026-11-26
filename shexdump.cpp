#include <cctype>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

bool cmpstrs(const char *s1, const char *s2) {
	while (*s1 && *s2 && *s1++ == *s2++);
	return *s1 == *s2 && *s1 == '\0';
}

void hex_into_str(std::string &str, int n) {
	static const char hexds[] = "0123456789abcdef";
	for (int i = 7; i >= 0; --i) {
		std::size_t d = static_cast<std::size_t>((n >> (i * 4)) & 0xF);
		str.push_back(hexds[d]);
	}
}

bool squeeze_cmp_output(const std::string &output, const std::string &prev,
int offset) {
	return cmpstrs(output.data() + offset, prev.data() + offset);
}

void scan_buffer_hexdump(const std::string &buf, int buflen, int n_columns,
int column_width, bool offset, int block_offset, bool squeeze, bool last_buf,
bool show_ascii) {
	static const char hexds[] = "0123456789abcdef";
	static std::string prev_line;
	static int n_repeats = 1;
	std::string output;
	// Reserve enough space in the output buffer to fit entire line:
	// 8 digits for offset number + 1 space + 3 characters for each byte
	// + 1 space for each column + 2 pipes + 1 character for each byte
	// + 1 newline + zero padding
	// 8 + 1 + 3 * width * n_columns + 2 + n_columns + 1 + 1
	const int bytes_per_line = column_width * n_columns;
	const int output_size = 3 * bytes_per_line + n_columns + 13;
	output.reserve(output_size);
	std::size_t ascii_pos = 0;
	for (int line = 0; line * bytes_per_line < buflen; ++line) {
		output.clear();
		int curr_line_pos = line * bytes_per_line;
		if (offset) {
			hex_into_str(output, curr_line_pos + block_offset);
			output.append("  ");
		}
		for (int col = 0; col < n_columns; ++col) {
			int buf_index = curr_line_pos + col * column_width;
			int line_lim = curr_line_pos + (col + 1) * column_width;
			for (int i = buf_index; i < line_lim && i < buflen; ++i) {
				unsigned char b = static_cast<unsigned char>(buf[i]);
				output.push_back(hexds[b>>4]);
				output.push_back(hexds[b&0xF]);
				output.push_back(' ');
			}
			output.push_back(' ');
		}
		if (show_ascii) {
			while (output.length() < ascii_pos) {
				output.push_back(' ');
			}
			if (ascii_pos == 0) {
				ascii_pos = output.length();
			}
			output.push_back('|');
			for (int i = curr_line_pos; i < curr_line_pos + bytes_per_line
			&& i < buflen; ++i) {
				if (std::isprint(buf[i])) {
					output.push_back(buf[i]);
				}
				else {
					output.push_back('.');
				}
			}
			output.push_back('|');
		}
		output.push_back('\n');
		if (!squeeze) {
			std::cout.write(output.data(), output.length());
		}
		else {
			if (squeeze_cmp_output(output, prev_line, offset ? 9 : 0)) {
				++n_repeats;
			}
			else {
				std::cout.write(prev_line.data(), prev_line.length());
				if (n_repeats > 1) {
					std::cout << "* " << n_repeats << '\n';
				}
				prev_line = output;
				n_repeats = 1;
			}
		}
	}
	if (squeeze && last_buf) {
		std::cout.write(prev_line.data(), prev_line.length());
		if (n_repeats > 1) {
			std::cout << "* " << n_repeats << '\n';
		}
	}
}

void print_hexdump(std::istream &input, int n_columns, int column_width,
bool offset, bool squeeze, bool show_ascii) {
	constexpr int width_multiple = 64;
	const int read_size = n_columns * column_width * width_multiple;
	std::string buf;
	buf.reserve(read_size);
	int block_offset = 0;
	while (input.read(&buf[0], read_size)) {
		int n_read = input.gcount();
		scan_buffer_hexdump(buf, n_read, n_columns, column_width, offset,
			block_offset, squeeze, input.eof(), show_ascii);
		block_offset += n_read;
	}
	int n_read = input.gcount();
	scan_buffer_hexdump(buf, n_read, n_columns, column_width, offset,
		block_offset, squeeze, input.eof(), show_ascii);
	if (offset) {
		block_offset += n_read;
		buf.clear();
		hex_into_str(buf, block_offset);
		std::cout << buf << '\n';
	}
}

int main(int argc, char *argv[]) {
	std::string filename;
	bool offset = false;
	int n_columns = 2;
	int column_width = 8;
	bool squeeze = false;
	bool show_ascii = false;
	std::function<void()> usage_exit = []() {
		std::cerr << "\nUsage: shexdump [filename] [-offset] [-columns c=2] "
			"[-column-width w=16] [-squeeze] [-ascii]\n";
		std::exit(1);
	};
	for (int i = 1; i < argc; ++i) {
		if (cmpstrs(argv[i], "-columns")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			try {
				n_columns = std::stoi(argv[i+1]);
			}
			catch (std::exception &ex) {
				std::cerr << "Error: Failed to convert columns value\n";
				usage_exit();
			}
			++i;
		}
		else if (cmpstrs(argv[i], "-column-width")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			try {
				column_width = std::stoi(argv[i+1]);
			}
			catch (std::exception &ex) {
				std::cerr << "Error: Failed to convert column-width value\n";
				usage_exit();
			}
			++i;
		}
		else if (cmpstrs(argv[i], "-offset")) {
			offset = true;
		}
		else if (cmpstrs(argv[i], "-squeeze")) {
			squeeze = true;
		}
		else if (cmpstrs(argv[i], "-ascii")) {
			show_ascii = true;
		}
		else {
			if (filename == "") {
				filename = argv[i];
			}
			else {
				std::cerr << "Error: Cannot handle multiple input files\n";
				usage_exit();
			}
		}
	}

	if (n_columns <= 0) {
		std::cerr << "Error: Must have at least one column\n";
		std::exit(1);
	}
	if (column_width <= 0) {
		std::cerr << "Error: Columns must be at least one byte wide\n";
		std::exit(1);
	}

	if (filename == "") {
		print_hexdump(std::cin, n_columns, column_width, offset, squeeze,
			show_ascii);
	}
	else {
		std::ifstream file(filename);
		if (!file.is_open()) {
			std::cerr << "Error could not open " << filename << '\n';
			std::exit(1);
		}
		print_hexdump(file, n_columns, column_width, offset, squeeze,
			show_ascii);
		file.close();
	}

	return 0;
}
