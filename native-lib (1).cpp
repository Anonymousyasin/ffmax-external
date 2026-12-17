#include <cstdio>
#include <thread>
#include <atomic>
#include <unistd.h>
#include "MemoryTool.h"
#include "Data.h"

int screenWidth, screenHeight;
std::atomic<pid_t> g_pid{-1};
std::atomic<uintptr_t> g_base{0};

const char *packageName = "com.dts.freefiremax";
const char *libName = "libil2cpp.so";

void GetScreenSize(int &width, int &height) {
    FILE *fp = popen("wm size", "r");
    if (!fp) return;
    char buffer[128]{};
    fgets(buffer, sizeof(buffer), fp);
    pclose(fp);
    sscanf(buffer, "Physical size: %dx%d", &width, &height);
}

void WatchGame() {
    while (true) {
        sleep(5);

        if (!mem.init(packageName, libName)) {
            g_pid.store(-1);
            g_base.store(0);
            continue;
        }

        if (mem.pid != g_pid.load()) {
            g_pid.store(mem.pid);
            g_base.store(0);
        }

        if (mem.base != g_base.load())
            g_base.store(mem.base);
    }
}

int main() {

    GetScreenSize(screenWidth, screenHeight);

    while (!mem.init(packageName, libName)) {
        sleep(5);
    }

    g_pid.store(mem.pid);
    g_base.store(mem.base);

    std::thread(WatchGame).detach();
    std::thread(StartAimSilent).detach();
    std::thread(UpdateAimMagnet).detach();

    Data();

    return 0;
}