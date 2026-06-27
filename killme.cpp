#include <chrono>
#include <iostream>
#include <thread>
#include <unistd.h>

int main() {
	int pid = getpid();
	std::cout << pid << '\n';
	for (;;) {
		std::this_thread::sleep_for(std::chrono::seconds(5));
		std::cout << "Still alive\n";
	}
	return 0;
}
