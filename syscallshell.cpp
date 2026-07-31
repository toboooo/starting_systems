#include <csignal>
#include <cstring>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <fcntl.h>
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

std::string substitute_vars(const std::string &line) {
	std::string replaced;
	int start = 0;
	int end = 0;
	bool in_single_quotes = false;
	bool in_double_quotes = false;
	bool escaped = false;
	while (start < line.length()) {
		for (; start < line.length(); ++start) {
			if (line[start] == '\\' && !in_single_quotes) {
				escaped ^= true;
				continue;
			}
			else if (line[start] == '\'') {
				if (!escaped && !in_double_quotes) {
					in_single_quotes ^= true;
				}
			}
			else if (line[start] == '"') {
				if (!escaped && !in_single_quotes) {
					in_double_quotes ^= true;
				}
			}
			else if (line[start] == '$' && !escaped && !in_single_quotes) {
				escaped = false;
				break;
			}
			escaped = false;
		}
		if (start == line.length() && end == 0) {
			break;
		}
		replaced.append(line.data() + end, start - end);
		end = start + 1;
		while (end < line.length() && (std::isalnum(line[end])
		|| line[end] == '_')) {
			++end;
		}
		if (end - start - 1 > 0) {
			std::string key;
			key.append(line.data() + start + 1, end - start - 1);
			char *var_value = std::getenv(key.data());
			if (var_value != NULL) {
				replaced.append(var_value);
			}
		}
		else if (line[start] == '$') {
			replaced.push_back('$');
		}
		start = end;
	}
	if (replaced.length() > 0) {
		replaced.append(line.data() + end, start - end);
		return replaced;
	}
	else {
		return line;
	}
}

std::vector<std::string> split_args(const std::string &line) {
	std::vector<std::string> split_line;
	int start = 0;
	while (start < line.length()) {
		std::string arg;
		while (std::isspace(line[start])) {
			++start;
		}
		int end = start;
		bool in_double_quotes = false;
		bool in_single_quotes = false;
		bool escaped = false;
		while (end < line.length() && (!std::isspace(line[end]) || escaped
		|| in_single_quotes || in_double_quotes)) {
			if (line[end] == '\'') {
				if (!escaped && !in_double_quotes) {
					in_single_quotes ^= true;
				}
				else {
					if (escaped && in_double_quotes) {
						arg.push_back('\\');
					}
					arg.push_back('\'');
				}
			}
			else if (line[end] == '"') {
				if (!escaped && !in_single_quotes) {
					in_double_quotes ^= true;
				}
				else {
					arg.push_back('"');
				}
			}
			else if (line[end] == '\\') {
				if (escaped || in_single_quotes) {
					arg.push_back('\\');
				}
				else if (!in_single_quotes) {
					escaped ^= true;
					++end;
					continue;
				}
			}
			else {
				if (escaped && in_double_quotes && line[end] != '$') {
					arg.push_back('\\');
				}
				arg.push_back(line[end]);
			}
			escaped = false;
			++end;
		}
		if (end > start) {
			split_line.push_back(arg);
			start = end;
		}
		else {
			break;
		}
	}
	return split_line;
}

bool open_extract_redirect_file(std::vector<std::string> &args,
int &redirect_fd) {
	for (int i = 1; i < args.size(); ++i) {
		if (args[i][0] != '>') {
			continue;
		}
		if (i == args.size() - 1) {
			std::cerr << "Error: No file name provided for redirection\n";
			return false;
		}
		if (args[i] == ">") {
			redirect_fd = open(args[i+1].data(), O_WRONLY | O_CREAT,
				S_IRUSR | S_IWUSR | S_IRGRP | S_IRGRP | S_IROTH);
			if (redirect_fd == -1) {
				std::cerr << "Error: Could not open file for redirection\n";
				return false;
			}
			args.resize(i);
			return true;
		}
		else if (args[i] == ">>") {
			redirect_fd = open(args[i+1].data(), O_WRONLY | O_APPEND | O_CREAT,
				S_IRUSR | S_IWUSR | S_IRGRP | S_IRGRP | S_IROTH);
			if (redirect_fd == -1) {
				std::cerr << "Error: Could not open file for redirection\n";
				return false;
			}
			args.resize(i);
			return true;
		}
		else {
			std::cerr << "Error: Bad redirection operator\n";
			return false;
		}
	}
	return true;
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

int call_exec(char **args, int redirect_fd) {
	g_pid = fork();
	if (g_pid == -1) {
		std::cerr << "syscall fork failed\n";
		return -1;
	}
	const int failed_exec = 0xB01D;
	if (g_pid == 0) {
		if (redirect_fd != -1) {
			int dup_out_chk = dup2(redirect_fd, 1);
			int dup_err_chk = dup2(redirect_fd, 2);
			if (dup_out_chk == -1 || dup_err_chk == -1) {
				std::cerr << "Error: Output redirection failed\n";
				std::exit(failed_exec);
			}
			close(redirect_fd);
		}
		int status = execve(args[0], args, environ);
		std::cerr << "execve failed: " << status << '\n';
		std::exit(failed_exec);
	}
	if (redirect_fd != -1) {
		close(redirect_fd);
	}
	int waitstatus;
	wait4(g_pid, &waitstatus, 0, NULL);
	g_pid = 0;
	waitstatus >>= 8;
	if (waitstatus == failed_exec) {
		std::cerr << "execve failed: " << waitstatus << '\n';
	}
	return waitstatus;
}

int call_command(std::vector<std::string> &args, int redirect_fd) {
	char **command_args = new char*[args.size()+1];
	for (int i = 0; i < args.size(); ++i) {
		command_args[i] = &args[i][0];
	}
	command_args[args.size()] = NULL;
	int status = call_exec(command_args, redirect_fd);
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
		line = substitute_vars(line);
		std::vector<std::string> args = split_args(line);
		if (args.size() == 0) {
			std::cerr << "no command\n";
			continue;
		}
		else if (args[0] == "") {
			std::cerr << "empty command\n";
			continue;
		}
		int redirect_fd = -1;
		bool redirect_check = open_extract_redirect_file(args, redirect_fd);
		if (!redirect_check) {
			continue;
		}
		std::string command_path = get_command(args[0].data());
		if (command_path == "") {
			continue;
		}
		args[0] = std::move(command_path);
		int status = call_command(args, redirect_fd);
		if (status != 0) {
			std::cerr << args[0] << ": exit status " << status << '\n';
		}
	}
	return 0;
}
