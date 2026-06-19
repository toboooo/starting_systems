#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
	if (argc == 1) {
		std::cerr << "Usage: cat [files]\n";
		return 1;
	}
	constexpr int read_size = 1024;
	std::string buf;
	buf.reserve(read_size);
	for (int i = 1; i < argc; ++i) {
		std::ifstream file(argv[i]);
		if (!file.is_open()) {
			std::cerr << "Error: Failed to open " << argv[i] << '\n';
			continue;
		}
		while (file.read(&buf[0], read_size - 1)) {
			std::cout.write(buf.data(), file.gcount());
		}
		std::cout.write(buf.data(), file.gcount());
		file.close();
	}
	return 0;
}
