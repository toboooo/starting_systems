#include <csignal>
#include <cstring>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <unistd.h>
#include <linux/limits.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/wait.h>

pid_t g_pid = 0;

void handle_interrupt(int signal) {
	if (g_pid == 0) {
		std::exit(130);
	}
}

void substitute_vars(std::string &line) {
	std::string replaced;
	int start = 0;
	int end = 0;
	while (start < line.length()) {
		for (; start < line.length() && line[start] != '$'; ++start);
		if (start == line.length() && end == 0) {
			break;
		}
		replaced.append(line.data() + end, start - end);
		end = start + 1;
		for (; end < line.length()
		&& (std::isalnum(line[end]) || line[end] == '_'); ++end);
		char temp = line[end];
		line[end] = '\0';
		char *var_value = std::getenv(line.data() + start + 1);
		line[end] = temp;
		if (var_value != NULL) {
			replaced.append(var_value);
		}
		start = end;
	}
	if (replaced.length() > 0) {
		replaced.append(line.data() + end, start - end);
		line = std::move(replaced);
	}
}

std::vector<std::string> split_line(const std::string &line) {
	std::vector<std::string> split_line;
	int i = 0;
	while (i < line.length()) {
		while (std::isspace(line[i])) {
			++i;
		}
		int j = i;
		while (j < line.length() && !std::isspace(line[j])) {
			++j;
		}
		if (j > i) {
			split_line.push_back(std::string(line.begin() + i,
				line.begin() + j));
		}
		i = j;
	}
	return split_line;
}

std::string get_command_path(const char *command) {
	char *path = std::getenv("PATH");
	if (path == NULL) {
		std::cerr << "Error: Could not get PATH environment variable\n";
		return "";
	}
	std::string command_path;
	int start = 0;
	int end = 0;
	int cmdlen = std::strlen(command);
	while (true) {
		for (; path[end] != ':' && path[end] != '\0'; ++end);
		int pthlen = end - start;
		command_path.clear();
		command_path.reserve(pthlen + cmdlen + 2);
		command_path.insert(0, path + start, pthlen);
		command_path.push_back('/');
		command_path.insert(pthlen + 1, command, cmdlen + 1);
		struct stat sb;
		int check = stat(command_path.data(), &sb);
		if (check == 0) {
			return command_path;
		}
		if (path[end] == '\0') {
			break;
		}
		++end;
		start = end;
	}
	std::cerr << command << ": command not found\n";
	return "";
}

std::string get_command(const char *command) {
	if (std::strstr(command, "..") != nullptr) {
		std::cerr << command << ": contains a relative path\n";
		return "";
	}
	else if (command[0] == '/') {
		return std::string(command);
	}
	else if (command[0] == '.') {
		char temp_path[PATH_MAX];
		char *cwd_path = getcwd(temp_path, PATH_MAX);
		if (cwd_path == NULL) {
			std::cerr << "Error: Failed to retrieve current directory\n";
			return "";
		}
		std::string command_path = cwd_path;
		command_path.insert(command_path.length(), command + 1);
		return command_path;
	}
	else {
		return get_command_path(command);
	}
}

int call_exec(char **args, char **environ) {
	g_pid = fork();
	if (g_pid == -1) {
		std::cerr << "syscall fork failed\n";
		return -1;
	}
	const int failed_exec = 0xB01D;
	if (g_pid == 0) {
		int status = execve(args[0], args, environ);
		std::cerr << "execve failed: " << status << '\n';
		std::exit(failed_exec);
	}
	int waitstatus;
	int pid = wait4(g_pid, &waitstatus, 0, NULL);
	g_pid = 0;
	waitstatus >>= 8;
	if (waitstatus == failed_exec) {
		std::cerr << "execve failed: " << waitstatus << '\n';
	}
	return waitstatus;
}

int call_command(std::vector<std::string> &args, char **environ) {
	char **command_args = new char*[args.size()+1];
	for (int i = 0; i < args.size(); ++i) {
		command_args[i] = &args[i][0];
	}
	command_args[args.size()] = NULL;
	int status = call_exec(command_args, environ);
	delete[] command_args;
	return status;
}

int main() {
	std::signal(SIGINT, handle_interrupt);
	std::string line;
	while (true) {
		std::cout << "> ";
		std::getline(std::cin, line);
		if (std::cin.eof()) {
			break;
		}
		substitute_vars(line);
		std::vector<std::string> args = split_line(line);
		if (args.size() == 0) {
			std::cerr << "no command\n";
			continue;
		}
		else if (args[0] == "") {
			std::cerr << "empty command\n";
			continue;
		}
		std::string command_path = get_command(args[0].data());
		if (command_path == "") {
			continue;
		}
		args[0] = std::move(command_path);
		int status = call_command(args, environ);
		if (status != 0) {
			std::cerr << args[0] << ": exit status " << status << '\n';
		}
	}
	return 0;
}
