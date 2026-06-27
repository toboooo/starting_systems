#include <csignal>
#include <iostream>

const char *g_mesg = "Standing here I realise You are just like me Trying to "
	"make history But who's to judge The right from wrong When our guard is "
	"down I think we'll both agree That violence breeds violence But in the "
	"end It has to be this way";
int g_start = 0;
int g_end = 0;
bool g_caught = false;

void interrupt_handler(int signal) {
	while (g_mesg[g_end] == ' ' && g_mesg[g_end] != '\0') {
		++g_end;
	}
	g_start = g_end;
	while (g_mesg[g_end] != ' ' && g_mesg[g_end] != '\0') {
		++g_end;
	}
	g_caught = true;
}

int main() {
	std::signal(SIGINT, interrupt_handler);
	for (;;) {
		if (g_caught) {
			std::cout << "\33[2K\r";
			std::cout.write(g_mesg + g_start, g_end - g_start);
			std::cout << '\n';
			g_caught = false;
			if (g_mesg[g_end] == '\0') {
				break;
			}
		}
	}
	return 0;
}
