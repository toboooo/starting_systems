#include <iostream>
#include <memory>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

std::string get_group_name(int target_gid) {
	int filed = open("/etc/group", 0, O_RDONLY);
	if (filed < 0) {
		std::cerr << "Error: Could not open /etc/group\n";
		std::exit(1);
	}
	constexpr int read_size = 512;
	std::unique_ptr<char[]> buf = std::unique_ptr<char[]>(new char[read_size]);
	std::string curr_name;
	std::string curr_gid;
	int colon_count = 0;
	bool read_name = true;
	bool read_gid = false;
	int n_read;
	int found_gid;
	while ((n_read = read(filed, buf.get(), read_size))) {
		for (int i = 0; i < n_read; ++i) {
			switch (buf[i]) {
			case '\n':
				read_name = true;
				colon_count = 0;
				curr_name.clear();
				curr_gid.clear();
				break;
			case ':':
				++colon_count;
				switch (colon_count) {
				case 1:
					read_name = false;
					break;
				case 2:
					read_gid = true;
					break;
				case 3:
					try {
						found_gid = std::stoi(curr_gid);
					}
					catch (...) {
						std::cerr << "Error: Read invalid GID from "
							"/etc/group\n";
						continue;
					}
					if (found_gid == target_gid) {
						close(filed);
						return curr_name;
					}
					read_gid = false;
					break;
				default:
					read_gid = false;
					break;
				}
				break;
			default:
				if (read_name) {
					curr_name.push_back(buf[i]);
				}
				else if (read_gid) {
					curr_gid.push_back(buf[i]);
				}
			}
		}
	}
	std::cerr << "Error: Could not find group with GID " << target_gid << '\n';
	close(filed);
	return "";
}

bool cmpstrs(const char *s1, const char *s2) {
	while (*s1 && *s2 && *s1++ == *s2++);
	return *s1 == *s2 && *s1 == '\0';
}

int main(int argc, char *argv[]) {
	if (argc > 2) {
		std::cerr << "Usage: getgroupname [-e|GID]\n";
		return 1;
	}
	int target_gid;
	if (argc == 1) {
		target_gid = getgid();
	}
	else if (cmpstrs(argv[1], "-e")) {
		target_gid = getegid();
	}
	else {
		try {
			target_gid = std::stoi(argv[1]);
		}
		catch (...) {
			std::cerr << "Error: Invalid GID\n";
			return 1;
		}
	}
	std::string group_name = get_group_name(target_gid);
	if (group_name != "") {
		std::cout << group_name << '\n';
	}
	return 0;
}
