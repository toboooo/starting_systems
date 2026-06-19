#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>

int write_buffer(const char *buf, int len) {
	int n_written = syscall(SYS_write, 1, buf, len);
	return n_written;
}

int write_error(const char *message, int len) {
	int n_written = syscall(SYS_write, 2, message, len);
	return n_written;
}

int cat_file_buffered(int file) {
	constexpr int read_size = 1024;
	char *buf = new char[read_size];
	int n_read;
	while ((n_read = syscall(SYS_read, file, buf, read_size))) {
		int n_written = write_buffer(buf, n_read);
		if (n_written < 0) {
			write_error("Failed to write\n", 16);
			goto error;
		}
	}
	syscall(SYS_fsync, file);
	delete[] buf;
	return 0;
	error:
	delete[] buf;
	return -1;
}

int main(int argc, char *argv[]) {
	if (argc == 1) {
		cat_file_buffered(0);
	}
	else {
		for (int i = 1; i < argc; ++i) {
			int file = syscall(SYS_open, argv[i], 0, O_RDONLY);
			if (file < 0) {
				write_error("Failed to open file\n", 20);
				syscall(SYS_exit, 1);
			}
			cat_file_buffered(file);
			syscall(SYS_close, file);
		}
	}
	syscall(SYS_exit, 0);
}
