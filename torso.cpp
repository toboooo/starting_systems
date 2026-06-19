#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

bool cmpstrs(const char *s1, const char *s2) {
	while (*s1 && *s2 && *s1++ == *s2++);
	return *s1 == *s2 && *s1 == '\0';
}

void print_torso(std::istream &input, int offset, int before, int after) {
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	int start = offset - before;
	int end = offset + after;
	int overall_pos = 0;
	static std::function<void(std::string&,int,int,int,int)>
	scan_buffer_bytes = [](std::string &buf, int buflen, int pos, int start,
	int end) {
		int start_point = -1;
		int end_point = buflen;
		if (pos + buflen >= start && pos < end) {
			start_point = std::max(start - pos, 0);
			end_point = std::min(end - pos, buflen);
		}
		if (start_point >= 0) {
			std::cout.write(buf.data() + start_point, end_point - start_point);
		}
	};
	while (overall_pos < end && input.read(&buf[0], read_size)) {
		int n_read = input.gcount();
		scan_buffer_bytes(buf, n_read, overall_pos, start, end);
		overall_pos += n_read;
	}
	if (overall_pos < end) {
		int n_read = input.gcount();
		scan_buffer_bytes(buf, n_read, overall_pos, start, end);
	}
}

void scan_buffer_lines(const std::string &buf, int buflen, int &line_count,
int start, int end) {
	int start_point;
	if (line_count >= start && line_count < end) {
		start_point = 0;
	}
	else {
		start_point = -1;
	}
	int end_point = buflen;
	for (int i = 0; i < buflen; ++i) {
		if (buf[i] == '\n') {
			++line_count;
			if (line_count >= end) {
				end_point = i + 1;
				break;
			}
			if (line_count == start && start_point == -1) {
				start_point = i + 1;
			}
		}
	}
	if (start_point >= 0) {
		std::cout.write(buf.data() + start_point, end_point - start_point);
	}
}

void print_torso_lines(std::istream &input, int offset, int before, int after) {
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	int start = offset - before;
	int end = offset + after;
	int line_count = 0;
	while (input.read(&buf[0], read_size)) {
		int n_read = input.gcount();
		scan_buffer_lines(buf, n_read, std::ref(line_count), start, end);
		if (line_count >= end) {
			break;
		}
	}
	if (line_count < end) {
		scan_buffer_lines(buf, input.gcount(), std::ref(line_count), start,
			end);
	}
}

// This implementation treats whitespace in front of a word as a part of that
// word. An alternative could ignore extra white space and simply print a space
// between each word. However, the desire here was to keep the structure of the
// file intact, i.e. no whitespace or formatting will be lost.
void scan_buffer_words(const std::string &buf, int buflen, int &word_count,
int start, int end, char prev_ch) {
	int start_point;
	if (word_count >= start && word_count < end) {
		start_point = 0;
	}
	else {
		start_point = -1;
	}
	int end_point = buflen;
	for (int i = 0; i < buflen; ++i) {
		if (std::isspace(buf[i]) && !std::isspace(prev_ch)) {
			++word_count;
		}
		if (word_count >= end) {
			end_point = i;
			break;
		}
		if (word_count == start && start_point == -1) {
			start_point = i;
		}
		prev_ch = buf[i];
	}
	if (start_point >= 0) {
		std::cout.write(buf.data() + start_point, end_point - start_point);
	}
}

void print_torso_words(std::istream &input, int offset, int before, int after) {
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	int start = offset - before;
	int end = offset + after;
	int word_count = 0;
	// prev_ch must start as whitespace or scan_buffer_words will count a 
	// non-existent line if the input stream begins with whitespace
	char prev_ch = ' ';
	while (input.read(&buf[0], read_size)) {
		int n_read = input.gcount();
		scan_buffer_words(buf, n_read, std::ref(word_count), start, end,
			prev_ch);
		if (word_count >= end) {
			break;
		}
		prev_ch = buf[n_read-1];
	}
	if (word_count < end) {
		int n_read = input.gcount();
		scan_buffer_words(buf, n_read, std::ref(word_count), start, end,
			prev_ch);
	}
}

int main(int argc, char *argv[]) {
	std::string filename;
	int offset = -1;
	int before = 128;
	int after = 128;
	bool add_newline = false;
	bool use_lines = false;
	bool use_words = false;
	std::function<void()> usage_exit = []() {
		std::cerr << "\nUsage: torso -offset n -before [b=128] -after [a=128] "
			"-from file [-lines|-words] [-newline]\n";
		std::exit(1);
	};
	int i = 1;
	while (i < argc) {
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
			i += 2;
		}
		else if (cmpstrs(argv[i], "-before")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			try {
				before = std::stoi(argv[i+1], nullptr, 0);
			}
			catch (std::exception &ex) {
				std::cerr << "Error: Failed to convert before value\n";
				usage_exit();
			}
			i += 2;
		}
		else if (cmpstrs(argv[i], "-after")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			// Just for fun, we'll do a different method for converting numbers
			char *end_ptr;
			after = std::strtol(argv[i+1], &end_ptr, 0);
			if (end_ptr == argv[i+1]) {
				std::cerr << "Error: Failed to convert after value\n";
				usage_exit();
			}
			i += 2;
		}
		else if (cmpstrs(argv[i], "-from")) {
			if (i + 1 >= argc) {
				usage_exit();
			}
			filename = argv[i+1];
			i += 2;
		}
		else if (cmpstrs(argv[i], "-newline")) {
			add_newline = true;
			++i;
		}
		else if (cmpstrs(argv[i], "-lines")) {
			use_lines = true;
			++i;
		}
		else if (cmpstrs(argv[i], "-words")) {
			use_words = true;
			++i;
		}
		else {
			usage_exit();
		}
	}

	if (offset <= -1) {
		std::cerr << "Error: Invalid offset value\n";
		usage_exit();
	}
	if (before < 0) {
		std::cerr << "Error: Invalid before value\n";
		usage_exit();
	}
	else if (offset - before < 0) {
		before = offset;
	}
	if (after < 0) {
		std::cerr << "Error: Invalid after value\n";
		usage_exit();
	}
	if (use_lines && use_words) {
		std::cerr << "Error: Cannot use words and lines\n";
		usage_exit();
	}

	if (filename == "") {
		if (use_lines) {
			print_torso_lines(std::cin, offset, before, after);
		}
		else if (use_words) {
			print_torso_words(std::cin, offset, before, after);
		}
		else {
			print_torso(std::cin, offset, before, after);
		}
	}
	else {
		std::ifstream file(filename);
		if (!file.is_open()) {
			std::cerr << "Error: Could not open " << filename << '\n';
			std::exit(1);
		}
		if (use_lines) {
			print_torso_lines(file, offset, before, after);
		}
		else if (use_words) {
			print_torso_words(file, offset, before, after);
		}
		else {
			print_torso(file, offset, before, after);
		}
		file.close();
	}
	if (add_newline) {
		std::cout << '\n';
	}

	return 0;
}
