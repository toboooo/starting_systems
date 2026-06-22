#include <iostream>
#include <memory>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	if (argc > 2) {
		std::cerr << "Usage: getusername [UID]\n";
		return 1;
	}
	int uid;
	if (argc == 1) {
		uid = getuid();
	}
	else {
		try {
			uid = std::stoi(argv[1]);
		}
		catch (...) {
			std::cerr << "Error: Invalid UID\n";
			return 1;
		}
	}
	int filed = open("/etc/passwd", 0, O_RDONLY);
	if (filed < 0) {
		std::cerr << "Error: Failed to open /etc/passwd\n";
		return 1;
	}
	constexpr int read_size = 512;
	std::unique_ptr<char[]> buf = std::unique_ptr<char[]>(new char[read_size]);
	std::string curr_name;
	std::string curr_uid;
	int n_read;
	bool read_name = true;
	bool read_uid = false;
	int colon_count = 0;
	int found_uid;
	while ((n_read = read(filed, buf.get(), read_size))) {
		for (int i = 0; i < n_read; ++i) {
			switch (buf[i]) {
			case '\n':
				read_name = true;
				colon_count = 0;
				curr_name.clear();
				curr_uid.clear();
				break;
			case ':':
				++colon_count;
				switch (colon_count) {
				case 1:
					read_name = false;
					break;
				case 2:
					read_uid = true;
					break;
				case 3:
					try {
						found_uid = std::stoi(curr_uid);
					}
					catch (...) {
						std::cerr << "Error: Invalid UID read from "
							"/etc/passwd: " << curr_uid << '\n';
						continue;
					}
					if (found_uid == uid) {
						std::cout << curr_name << '\n';
						goto finished;
					}
					break;
				default:
					read_uid = false;
				}
				break;
			default:
				if (read_name) {
					curr_name.push_back(buf[i]);
				}
				else if (read_uid) {
					curr_uid.push_back(buf[i]);
				}
			}
		}
	}
	std::cerr << "Could not find username with UID " << uid << '\n';
	close(filed);
	return 1;

	finished:
	close(filed);
	return 0;
}
