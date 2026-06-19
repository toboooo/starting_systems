#include <string>
#include <sys/syscall.h>
#include <unistd.h>

int main() {
	std::string hello = "hello, world!\n";
	syscall(SYS_write, 1, hello.data(), hello.length());
	return 0;
}
