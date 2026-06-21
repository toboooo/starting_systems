#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	if (argc != 3) {
		std::cerr << "Usage: chmod <mode> <file>\n";
		return 1;
	}
	std::string input_mode(argv[1]);
	mode_t mode_value = 0;
	if (std::all_of(input_mode.begin(), input_mode.end(), ::isdigit)) {
		if (input_mode.length() != 3) {
			std::cerr << "Error: Invalid permission mode\n";
			return 1;
		}
		try {
			mode_value = static_cast<mode_t>(std::stoi(input_mode, nullptr, 8));
		}
		catch (std::exception &ex) {
			std::cerr << "Error: Invalid permission mode\n";
			return 1;
		}
	}
	else if (input_mode.length() == 3) {
		struct stat sb;
		int check = stat(argv[2], &sb);
		if (check < 0) {
			std::cerr << "Error: Could not modify permissions\n";
			return 1;
		}
		mode_t curr_mode = sb.st_mode;
		int perm_shift;
		switch (input_mode[2]) {
		case 'r':
			perm_shift = 2;
			break;
		case 'w':
			perm_shift = 1;
			break;
		case 'x':
			perm_shift = 0;
			break;
		default:
			std::cerr << "Error: Invalid permission mode\n";
			return 1;
		}
		unsigned int perm_mask;
		switch (input_mode[0]) {
		case 'u':
			perm_mask = 1 << (6 + perm_shift);
			break;
		case 'g':
			perm_mask = 1 << (3 + perm_shift);
			break;
		case 'o':
			perm_mask = 1 << perm_shift;
			break;
		case 'a':
			perm_mask = 0111 << perm_shift;
			break;
		default:
			std::cerr << "Error: Invalid permission mode\n";
			return 1;
		}
		switch (input_mode[1]) {
		case '+':
			curr_mode |= perm_mask;
			break;
		case '-':
			curr_mode &= (~perm_mask);
			break;
		default:
			std::cerr << "Error: Invalid permission mode\n";
			return 1;
		}
		mode_value = curr_mode;
	}
	else if (input_mode.length() == 9) {
		int perm_shift = 0;
		mode_t curr_mode = 0;
		for (const char c : input_mode) {
			curr_mode <<= 1;
			char expected;
			switch (perm_shift) {
			case 0:
				expected = 'r';
				break;
			case 1:
				expected = 'w';
				break;
			case 2:
				expected = 'x';
				break;
			}
			if (c == expected) {
				curr_mode |= 1;
			}
			else if (c != '-') {
				std::cerr << "Error: Invalid permission mode\n";
				return 1;
			}
			perm_shift = perm_shift == 2 ? 0 : perm_shift + 1;
		}
		mode_value = curr_mode;
	}
	else {
		std::cerr << "Error: Invalid permission mode\n";
		return 1;
	}

	int check = chmod(argv[2], mode_value);
	if (check < 0) {
		std::cerr << "Error: Could not modify permissions\n";
		return 1;
	}
	return 0;
}
