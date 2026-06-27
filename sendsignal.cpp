#include <csignal>
#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
	if (argc != 3) {
		std::cerr << "Usage: sendsignal <pid> <signal>\n";
		return 1;
	}
	int pid, signal;
	try {
		pid = std::stoi(argv[1]);
	}
	catch (...) {
		std::cerr << "Error: Invalid PID\n";
		return 1;
	}
	try {
		signal = std::stoi(argv[2]);
	}
	catch (...) {
		std::cerr << "Error: Invalid signal\n";
		return 1;
	}
	int check = kill(pid, signal);
	if (check) {
		std::cerr << "Error: Failed to send signal " << signal << " to PID: "
			<< pid << '\n';
		return 1;
	}
	return 0;
}
