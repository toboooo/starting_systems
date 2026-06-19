#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

const char *usage_err = "Usage: printperm <file>\n";
const int usage_err_len = strlen(usage_err);
const char *check_err = "Unable to check permissions\n";
const int check_err_len = strlen(check_err);

int main(int argc, char *argv[]) {
	if (argc != 2) {
		syscall(SYS_write, 2, usage_err, usage_err_len);
		syscall(SYS_exit, 1);
	}
	struct stat sb;
	int check = syscall(SYS_stat, argv[1], &sb);
	if (check != 0) {
		syscall(SYS_write, 2, check_err, check_err_len);
		syscall(SYS_exit, 1);
	}
	int name_len = strlen(argv[1]);
	syscall(SYS_write, 1, argv[1], name_len);
	syscall(SYS_write, 1, ": ", 2);
	char perms[10];
	perms[0] = sb.st_mode & S_IRUSR ? 'r' : '-';
	perms[1] = sb.st_mode & S_IWUSR ? 'w' : '-';
	perms[2] = sb.st_mode & S_IXUSR ? 'x' : '-';
	perms[3] = sb.st_mode & S_IRGRP ? 'r' : '-';
	perms[4] = sb.st_mode & S_IWGRP ? 'w' : '-';
	perms[5] = sb.st_mode & S_IXGRP ? 'x' : '-';
	perms[6] = sb.st_mode & S_IROTH ? 'r' : '-';
	perms[7] = sb.st_mode & S_IWOTH ? 'w' : '-';
	perms[8] = sb.st_mode & S_IXOTH ? 'x' : '-';
	perms[9] = '\n';
	syscall(SYS_write, 1, perms, 10);
	syscall(SYS_exit, 0);
}
