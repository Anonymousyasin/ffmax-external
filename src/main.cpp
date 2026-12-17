#include "Android_draw/draw.h"
#include "ui/theme/theme.hpp"
#include "ui/bar.hpp"
#include "ui/menu.hpp"
#include "other/memory.hpp"
#include "func/visuals.hpp"
#include "protect/oxorany.hpp"
#include "game/data.hpp"
#include <cstdio>
#include <string>
#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <curl/curl.h>
#include <json.hpp>
#include <random>
#include <chrono>
#include <fstream>
#include <cstring>

using json = nlohmann::json;

// ─────────────────────────────────────────────────────────────────────────────
//  ANSI COLOR DEFINES
// ─────────────────────────────────────────────────────────────────────────────

#define COL_RESET    "\033[0m"
#define COL_BOLD     "\033[1m"
#define COL_DIM      "\033[2m"
#define COL_RED      "\033[38;5;196m"
#define COL_GREEN    "\033[38;5;46m"
#define COL_YELLOW   "\033[38;5;226m"
#define COL_CYAN     "\033[38;5;51m"
#define COL_MAGENTA  "\033[38;5;135m"
#define COL_WHITE    "\033[38;5;255m"
#define COL_GRAY     "\033[38;5;240m"
#define COL_ORANGE   "\033[38;5;208m"
#define COL_PURPLE   "\033[38;5;93m"
#define COL_LBLUE    "\033[38;5;39m"

// ─────────────────────────────────────────────────────────────────────────────
//  KEY SAVE PATHS
// ─────────────────────────────────────────────────────────────────────────────

#define KEY_SAVE_PATH_PRIMARY  "/data/local/tmp/.inf_key"
#define KEY_SAVE_PATH_FALLBACK "/tmp/.inf_key"

// ─────────────────────────────────────────────────────────────────────────────
//  CURL WRITE CALLBACK
// ─────────────────────────────────────────────────────────────────────────────

struct MemoryChunk {
    char*  memory;
    size_t size;
};

static size_t WriteMemoryCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t       realsize = size * nmemb;
    MemoryChunk* mem      = (MemoryChunk*)userp;

    char* ptr = (char*)realloc(mem->memory, mem->size + realsize + 1);
    if (!ptr) return 0;

    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

// ─────────────────────────────────────────────────────────────────────────────
//  TERMINAL UI HELPERS
// ─────────────────────────────────────────────────────────────────────────────

static void clear_screen() {
    printf("\033[2J\033[H");
    fflush(stdout);
}

static void print_line_char(char fill, const char* color, int width = 60) {
    printf("%s", color);
    for (int i = 0; i < width; i++) putchar(fill);
    printf("%s\n", COL_RESET);
}

static void print_centered(const char* text, const char* color = COL_WHITE, int width = 60) {
    int len = (int)strlen(text);
    int pad = (width - len) / 2;
    if (pad < 0) pad = 0;
    printf("%s%*s%s%*s%s\n", color, pad, "", text, pad + (len % 2 ? 1 : 0), "", COL_RESET);
}

static void print_banner() {
    clear_screen();

    printf("\n");
    print_line_char('=', COL_MAGENTA);

    // Top border row
    printf("%s|%s%*s%s|\n", COL_MAGENTA, COL_RESET, 58, "", COL_MAGENTA);

    // Title
    printf("%s|%s", COL_MAGENTA, COL_RESET);
    {
        const char* t    = "INFINITY TEAM";
        int         len  = (int)strlen(t);
        int         pad  = (58 - len) / 2;
        printf("%s%*s%s%s%*s", COL_BOLD COL_CYAN, pad, "", t, COL_RESET,
               pad + (len % 2 ? 1 : 0), "");
    }
    printf("%s|\n", COL_MAGENTA);

    // Subtitle
    printf("%s|%s", COL_MAGENTA, COL_RESET);
    {
        const char* t   = "OpenGL Shell ImGui Script  v3.0";
        int         len = (int)strlen(t);
        int         pad = (58 - len) / 2;
        printf("%s%*s%s%s%*s", COL_LBLUE, pad, "", t, COL_RESET,
               pad + (len % 2 ? 1 : 0), "");
    }
    printf("%s|\n", COL_MAGENTA);

    // Devline
    printf("%s|%s", COL_MAGENTA, COL_RESET);
    {
        const char* t   = "Developed by Infinity Team";
        int         len = (int)strlen(t);
        int         pad = (58 - len) / 2;
        printf("%s%*s%s%s%*s", COL_DIM COL_GRAY, pad, "", t, COL_RESET,
               pad + (len % 2 ? 1 : 0), "");
    }
    printf("%s|\n", COL_MAGENTA);

    // Bottom border row
    printf("%s|%s%*s%s|\n", COL_MAGENTA, COL_RESET, 58, "", COL_MAGENTA);

    print_line_char('=', COL_MAGENTA);
    printf("\n");
    fflush(stdout);
}

static void print_section(const char* title) {
    printf("\n%s%s  %s  %s\n", COL_BOLD, COL_PURPLE, title, COL_RESET);
    print_line_char('-', COL_GRAY);
}

static void print_status(const char* label, const char* value,
                         const char* val_color = COL_WHITE) {
    printf("  %s%-22s%s %s%s%s\n",
           COL_GRAY, label, COL_RESET,
           val_color, value, COL_RESET);
}

static void print_error(const char* msg) {
    printf("  %s[FAIL]%s  %s%s%s\n",
           COL_RED, COL_RESET, COL_WHITE, msg, COL_RESET);
    fflush(stdout);
}

static void print_success(const char* msg) {
    printf("  %s[ OK ]%s  %s%s%s\n",
           COL_GREEN, COL_RESET, COL_WHITE, msg, COL_RESET);
    fflush(stdout);
}

static void print_warn(const char* msg) {
    printf("  %s[WARN]%s  %s%s%s\n",
           COL_YELLOW, COL_RESET, COL_WHITE, msg, COL_RESET);
    fflush(stdout);
}

static void print_info(const char* label, const char* value) {
    printf("  %s[ i ]%s  %s%-18s%s  %s%s%s\n",
           COL_CYAN, COL_RESET,
           COL_GRAY, label, COL_RESET,
           COL_WHITE, value, COL_RESET);
    fflush(stdout);
}

static void print_loading(const char* msg) {
    printf("  %s[ * ]%s  %s%s%s", COL_YELLOW, COL_RESET, COL_DIM, msg, COL_RESET);
    fflush(stdout);
    usleep(500000);
    printf("  %s%s%s\n", COL_GREEN, "Done", COL_RESET);
    fflush(stdout);
}

// Progress bar (0-100)
static void print_progress(const char* label, int pct) {
    int  filled = (pct * 30) / 100;
    int  empty  = 30 - filled;
    printf("  %s%s%s  [", COL_GRAY, label, COL_RESET);
    printf("%s", COL_GREEN);
    for (int i = 0; i < filled; i++) printf("#");
    printf("%s", COL_GRAY);
    for (int i = 0; i < empty; i++) printf("-");
    printf("%s] %s%3d%%%s\n", COL_RESET, COL_WHITE, pct, COL_RESET);
    fflush(stdout);
}

static void animate_loading(const char* label, int steps = 20) {
    for (int i = 0; i <= steps; i++) {
        printf("\r");
        print_progress(label, (i * 100) / steps);
        usleep(40000);
    }
    printf("\n");
}

// Input with standard echo for better compatibility
static std::string get_input(const char* prompt) {
    printf("\n  %s>%s %s%s%s ", COL_MAGENTA, COL_RESET, COL_BOLD, prompt, COL_RESET);
    fflush(stdout);

    char buffer[256];
    if (fgets(buffer, sizeof(buffer), stdin) == nullptr) buffer[0] = 0;
    buffer[strcspn(buffer, "\n")] = 0;

    return std::string(buffer);
}

// ─────────────────────────────────────────────────────────────────────────────
//  KEY PERSISTENCE
// ─────────────────────────────────────────────────────────────────────────────

static bool save_key(const std::string& key) {
    const char* paths[] = { KEY_SAVE_PATH_PRIMARY, KEY_SAVE_PATH_FALLBACK, nullptr };
    for (int i = 0; paths[i]; i++) {
        FILE* fp = fopen(paths[i], "w");
        if (fp) {
            fprintf(fp, "%s", key.c_str());
            fclose(fp);
            return true;
        }
    }
    return false;
}

static std::string load_saved_key() {
    const char* paths[] = { KEY_SAVE_PATH_PRIMARY, KEY_SAVE_PATH_FALLBACK, nullptr };
    for (int i = 0; paths[i]; i++) {
        FILE* fp = fopen(paths[i], "r");
        if (fp) {
            char buf[256] = {0};
            if (fgets(buf, sizeof(buf), fp)) {
                fclose(fp);
                buf[strcspn(buf, "\n")] = 0;
                if (strlen(buf) > 0) return std::string(buf);
            } else {
                fclose(fp);
            }
        }
    }
    return "";
}

static void delete_saved_key() {
    remove(KEY_SAVE_PATH_PRIMARY);
    remove(KEY_SAVE_PATH_FALLBACK);
}

// ─────────────────────────────────────────────────────────────────────────────
//  HWID & CLIPBOARD
// ─────────────────────────────────────────────────────────────────────────────

static std::string get_clipboard_text() {
    char buffer[512];
    std::string clipboard;
    // Use service call to get clipboard text on Android
    FILE* fp = popen("service call clipboard 2 2>/dev/null | grep -oE '[a-f0-9]{8}' | xargs | sed 's/ //g' | xxd -r -p", "r");
    if (!fp) {
        // Fallback for some devices/versions
        fp = popen("content query --uri content://settings/system --where \"name='clipboard'\" 2>/dev/null", "r");
    }
    
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp)) {
            clipboard = buffer;
        }
        pclose(fp);
        clipboard.erase(clipboard.find_last_not_of(" \n\r\t") + 1);
    }
    return clipboard;
}

static std::string get_hwid() {
    char   buffer[128];
    std::string hwid;

    // Try android_id first
    FILE* fp = popen("settings get secure android_id 2>/dev/null", "r");
    if (fp) {
        if (fgets(buffer, sizeof(buffer), fp))
            hwid = buffer;
        pclose(fp);
        hwid.erase(hwid.find_last_not_of(" \n\r\t") + 1);
    }

    // Fallback: serial number
    if (hwid.empty() || hwid == "null") {
        fp = popen("getprop ro.serialno 2>/dev/null", "r");
        if (fp) {
            if (fgets(buffer, sizeof(buffer), fp))
                hwid = buffer;
            pclose(fp);
            hwid.erase(hwid.find_last_not_of(" \n\r\t") + 1);
        }
    }

    if (hwid.empty() || hwid == "null") hwid = "unknown_device";

    // Simple hash
    unsigned long hash = 5381;
    for (char c : hwid) hash = ((hash << 5) + hash) + (unsigned char)c;
    
    char final_hwid[32];
    snprintf(final_hwid, sizeof(final_hwid), "%08lX", hash);
    return std::string(final_hwid);
}

// ─────────────────────────────────────────────────────────────────────────────
//  VPN CHECK
// ─────────────────────────────────────────────────────────────────────────────

static bool check_vpn() {
    FILE* fp = popen("ip addr show 2>/dev/null", "r");
    if (!fp) return false;

    char buf[512];
    bool found = false;
    while (fgets(buf, sizeof(buf), fp)) {
        if (strstr(buf, "tun0") || strstr(buf, "ppp0") || strstr(buf, "utun")) {
            found = true;
            break;
        }
    }
    pclose(fp);
    return found;
}

// ─────────────────────────────────────────────────────────────────────────────
//  LOGIN API
// ─────────────────────────────────────────────────────────────────────────────

static bool perform_login(const std::string& key, const std::string& hwid, std::string& out_msg) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        out_msg = "CURL Init Failed";
        return false;
    }

    MemoryChunk chunk = { (char*)malloc(1), 0 };
    chunk.memory[0] = 0;

    // Updated to use the new server URL with POST request (using only FreeFire)
    std::string url = "https://deadcheats.vuna.in/connect";
    std::string post_data = "FreeFire=" + key;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&chunk);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        out_msg = "Connection Error: " + std::string(curl_easy_strerror(res));
        free(chunk.memory);
        return false;
    }

    try {
        // First, check if the response is valid JSON
        auto j = json::parse(chunk.memory);
        
        // Check for common success indicators in JSON
        bool success = false;
        if (j.contains("status")) {
            std::string status = j["status"].get<std::string>();
            if (status == "success" || status == "true" || status == "1" || status == "OK") success = true;
        } else if (j.contains("success")) {
            if (j["success"].is_boolean()) success = j["success"].get<bool>();
            else if (j["success"].is_string()) {
                std::string s = j["success"].get<std::string>();
                if (s == "true" || s == "1" || s == "success") success = true;
            }
        }

        if (success) {
            out_msg = j.contains("message") ? j["message"].get<std::string>() : "Login Successful";
            free(chunk.memory);
            return true;
        } else {
            out_msg = j.contains("message") ? j["message"].get<std::string>() : "Invalid Key or Server Error";
            free(chunk.memory);
            return false;
        }
    } catch (...) {
        // If not JSON, check for plain text success indicators
        std::string resp = chunk.memory;
        // Convert to lowercase for easier checking
        for(auto &c : resp) c = tolower(c);

        if (resp.find("success") != std::string::npos || 
            resp.find("valid") != std::string::npos || 
            resp.find("true") != std::string::npos ||
            resp.find("ok") != std::string::npos) {
            out_msg = "Login Successful";
            free(chunk.memory);
            return true;
        }
        
        out_msg = "Server Response: " + std::string(chunk.memory);
        free(chunk.memory);
        return false;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    // ── Banner ────────────────────────────────────────────────────────────────
    print_banner();

    // ── Security: VPN Check ───────────────────────────────────────────────────
    print_section("Security Check");
    printf("  %s[ * ]%s  Scanning network interfaces...\n", COL_YELLOW, COL_RESET);
    fflush(stdout);
    usleep(600000);

    if (check_vpn()) {
        print_error("VPN / Proxy detected on active interface.");
        print_warn("Disable VPN completely and restart.");
        printf("\n");
        print_line_char('=', COL_RED);
        sleep(3);
        return -1;
    }
    print_success("Clean connection verified - No VPN detected");

    // ── Device Info ───────────────────────────────────────────────────────────
    print_section("Device");
    std::string hwid = get_hwid();
    print_info("Hardware ID :", hwid.c_str());

    // ── Authentication ────────────────────────────────────────────────────────
    print_section("Authentication");

    bool        authenticated = false;
    std::string auth_message;
    int         attempts = 0;

    // Try saved key first
    std::string saved_key = load_saved_key();
    if (!saved_key.empty()) {
        std::string masked = saved_key;
        if (saved_key.length() > 8) {
            masked = saved_key.substr(0, 4) + "..." + saved_key.substr(saved_key.length() - 4);
        }
        print_info("Saved key :", masked.c_str());
        printf("  %s[ * ]%s  Auto-verifying saved key...\n", COL_YELLOW, COL_RESET);
        fflush(stdout);
        usleep(500000);

        if (perform_login(saved_key, hwid, auth_message)) {
            authenticated = true;
            print_success(auth_message.c_str());
            print_info("Key status :", "Valid (loaded from cache)");
        } else {
            print_warn("Saved key is no longer valid.");
            delete_saved_key();
            usleep(300000);
            printf("  %s[ i ]%s  Please enter your key manually.\n", COL_CYAN, COL_RESET);
        }
    }

    // Manual key entry loop
    while (!authenticated && attempts < 3) {
        if (attempts > 0) {
            printf("\n  %s[!]%s  Attempt %s%d / 3%s failed.\n",
                   COL_RED, COL_RESET, COL_BOLD, attempts, COL_RESET);
        }

        printf("\n");
        print_line_char('-', COL_GRAY);

        // Auto-paste logic
        std::string key;
        std::string clipboard = get_clipboard_text();
        
        if (!clipboard.empty() && clipboard.length() > 10) {
            printf("  %s[ * ]%s  Found key in clipboard: %s%s%s\n", 
                   COL_CYAN, COL_RESET, COL_BOLD, 
                   (clipboard.length() > 8 ? (clipboard.substr(0,4) + "..." + clipboard.substr(clipboard.length()-4)).c_str() : clipboard.c_str()), 
                   COL_RESET);
            printf("  %s[ ? ]%s  Use this key? (Y/n): ", COL_YELLOW, COL_RESET);
            fflush(stdout);
            
            char choice = 'y';
            char input_buf[16];
            if (fgets(input_buf, sizeof(input_buf), stdin)) {
                if (input_buf[0] == 'n' || input_buf[0] == 'N') choice = 'n';
            }
            
            if (choice == 'y' || choice == 'Y') {
                key = clipboard;
            }
        }

        if (key.empty()) {
            key = get_input("Enter license key");
        }

        if (key.empty()) {
            print_error("Key cannot be empty.");
            attempts++;
            continue;
        }

        printf("  %s[ * ]%s  Verifying license...\n", COL_YELLOW, COL_RESET);
        fflush(stdout);
        usleep(400000);

        if (perform_login(key, hwid, auth_message)) {
            authenticated = true;
            printf("\n");
            print_success(auth_message.c_str());

            if (save_key(key)) {
                print_info("Key cached at :", KEY_SAVE_PATH_PRIMARY);
            }
        } else {
            print_error(auth_message.c_str());
            attempts++;
        }
    }

    if (!authenticated) {
        printf("\n");
        print_error("Maximum attempts reached. Access denied.");
        printf("\n");
        print_line_char('=', COL_RED);
        sleep(4);
        return -1;
    }

    // ── Launch Sequence ───────────────────────────────────────────────────────
    print_section("Launching");
    printf("\n");
    print_loading("Initializing overlay");
    print_loading("Loading ImGui context");
    print_loading("Binding OpenGL surface");
    print_loading("Setting up touch input");
    print_loading("Injecting modules");

    printf("\n");
    animate_loading("Loading assets", 25);

    printf("\n");
    printf("  %s%s[ ACCESS GRANTED ]%s\n\n", COL_BOLD, COL_GREEN, COL_RESET);
    print_line_char('=', COL_GREEN);

    sleep(1);
    clear_screen();

    // ── OpenGL / ImGui Draw Loop ──────────────────────────────────────────────
    screen_config();

    int max_size = (displayInfo.height > displayInfo.width ? displayInfo.height : displayInfo.width);
    int min_size = (displayInfo.height < displayInfo.width ? displayInfo.height : displayInfo.width);

    g_sw = static_cast<float>(max_size);
    g_sh = static_cast<float>(min_size);

    native_window_screen_x = max_size;
    native_window_screen_y = max_size;

    if (!initGUI_draw(native_window_screen_x, native_window_screen_y, true)) return -1;

    touch::init(max_size, min_size, (uint8_t)displayInfo.orientation);

    game::init();

    static float alpha = 0.f;
    static bool  prev  = false;
    static int vpn_counter = 0;

    while (true) {
        drawBegin();

        bool run = game::valid();

        if (++vpn_counter > 600) {
            vpn_counter = 0;
            if (check_vpn()) {
                drawEnd();
                fprintf(stderr, "\n[INFINITY] VPN detected at runtime. Closing.\n");
                sleep(2);
                return -1;
            }
        }

#if defined(__x86_64__)
        bool is_landscape = (displayInfo.orientation == 0 || displayInfo.orientation == 2);
#else
        bool is_landscape = (displayInfo.orientation == 1 || displayInfo.orientation == 3);
#endif

        if (run && !prev)       prev = true;
        else if (!run && prev)  prev = false;

        if (is_landscape) {
            ImGuiIO& io = ImGui::GetIO();
            float    dt = io.DeltaTime;
            if (dt <= 0.f || dt > 0.1f) dt = 0.016f;

            float target = run ? 1.f : 0.f;
            float spd    = run ? 4.f : 6.f;

            if (alpha < target) {
                alpha += dt * spd;
                if (alpha > target) alpha = target;
            } else if (alpha > target) {
                alpha -= dt * spd;
                if (alpha < target) alpha = target;
            }

            ui::bar::set_game_alpha(alpha);

            if (alpha > 0.001f) {
                ui::menu::render();
            }

            if (run && proc::lib != 0) {
                data::update();
                game::check_lib(data::players.empty() ? 0 : 1);
                visuals::draw();
            }
        }

        bool vis = ui::bar::g_open;
        drawEnd();
        usleep(vis ? 1500 : 4000);
    }

    shutdown();
    return 0;
}
