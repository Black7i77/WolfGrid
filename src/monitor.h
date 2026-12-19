#pragma once
#include <algorithm>
#include <cmath>
#include <dirent.h>
#include <fstream>
#include <glob.h>
#include <map>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
using std::string;
using std::vector;
using U64 = unsigned long long;

struct App {
    string name;
    double mib = 0, cpu = 0; // RSS sum, percent of all logical CPUs
    int count = 0;
};
struct Stats {
    double cpu = -1, used = 0, total = 0, down = -1, up = -1, temp = -1, uptime = 0;
    int cores = 0;
    vector<App> apps;
    double ram() const { return total > 0 ? used / total : 0; }
    void order() {
        std::sort(apps.begin(), apps.end(), [](const App& a, const App& b) {
            return a.mib != b.mib ? a.mib > b.mib : a.name < b.name;
        });
    }
};
struct Monitor {
    string proc, sys;
    struct Counters {
        U64 rx, tx;
    };
    std::map<string, Counters> prevNet;
    std::map<string, U64> prevTicks;
    U64 prevAll = 0, prevIdle = 0;
    double prevTime = -1;
    bool sampled = false;
    vector<string> sensors;
    Monitor(string p = "/proc", string s = "/sys") : proc(p), sys(s) { detect(); }
    static string one(const string& path) {
        string line;
        std::getline(std::ifstream(path), line);
        return line;
    }
    static vector<string> files(string pattern) {
        glob_t g{};
        vector<string> out;
        if (!glob(pattern.c_str(), 0, nullptr, &g))
            for (size_t i = 0; i < g.gl_pathc; ++i)
                out.push_back(g.gl_pathv[i]);
        globfree(&g);
        return out;
    }
    void detect() {
        sensors.clear();
        for (auto& path : files(sys + "/class/hwmon/hwmon*")) {
            auto name = one(path + "/name");
            if (name == "coretemp" || name == "k10temp" || name == "zenpower" || name == "cpu_thermal" ||
                name == "k8temp")
                for (auto& f : files(path + "/temp*_input"))
                    sensors.push_back(f);
        }
        for (auto& path : files(sys + "/class/thermal/thermal_zone*")) {
            auto type = one(path + "/type");
            if (type.find("cpu") != string::npos || type == "x86_pkg_temp" || type == "soc-thermal")
                sensors.push_back(path + "/temp");
        }
    }
    Stats sample(double now) {
        Stats s;
        std::ifstream(proc + "/uptime") >> s.uptime;
        const double dt = now - prevTime;
        string line, key;
        U64 all = 0, idle = 0, num = 0;
        std::ifstream stat(proc + "/stat");
        while (std::getline(stat, line) && line.compare(0, 3, "cpu") == 0) {
            std::istringstream in(line);
            in >> key;
            if (key != "cpu") {
                ++s.cores;
                continue;
            }
            for (int i = 0; i < 8 && in >> num; i++) {
                all += num;
                if (i == 3 || i == 4)
                    idle += num;
            }
        }
        U64 diff = (all > prevAll && prevAll) ? all - prevAll : 0;
        if (diff && idle >= prevIdle)
            s.cpu = 100. * (1. - std::min(1., double(idle - prevIdle) / diff));
        prevAll = all;
        prevIdle = idle;
        std::ifstream mem(proc + "/meminfo");
        double avail = -1;
        while (std::getline(mem, line)) {
            std::istringstream in(line);
            if (!(in >> key >> num))
                continue;
            if (key == "MemTotal:")
                s.total = num / 1048576.;
            if (key == "MemAvailable:")
                avail = num / 1048576.;
        }
        if (avail < 0)
            s.total = 0;
        s.used = std::max(0., s.total - avail);
        if (!s.total)
            s.used = 0;
        std::map<string, Counters> net;
        std::ifstream dev(proc + "/net/dev");
        if (dev && sampled && dt > 0)
            s.down = s.up = 0;
        while (std::getline(dev, line)) {
            size_t i = line.rfind(':');
            if (i == string::npos)
                continue;
            string iface = line.substr(0, i);
            iface.erase(0, iface.find_first_not_of(" \t"));
            if (iface == "lo")
                continue;
            std::istringstream row(line.substr(i + 1));
            U64 v[9] = {};
            for (int k = 0; k < 9; k++)
                row >> v[k];
            if (!row)
                continue;
            Counters c{v[0], v[8]};
            net[iface] = c;
            auto old = prevNet.find(iface);
            if (old != prevNet.end() && s.down >= 0) {
                if (c.rx >= old->second.rx)
                    s.down += (c.rx - old->second.rx) / dt;
                if (c.tx >= old->second.tx)
                    s.up += (c.tx - old->second.tx) / dt;
            }
        }
        prevNet.swap(net);
        prevTime = now;
        sampled = true;
        for (auto& f : sensors) {
            double t;
            if (std::ifstream(f) >> t && t > 1000 && t < 150000)
                s.temp = std::max(s.temp, t / 1000.);
        }
        std::map<string, App> groups;
        std::map<string, U64> ticks;
        DIR* dir = opendir(proc.c_str());
        if (dir) {
            const double page = sysconf(_SC_PAGESIZE) / 1048576.;
            while (auto ent = readdir(dir)) {
                if (!isdigit((unsigned char)ent->d_name[0]))
                    continue;
                string pid = ent->d_name;
                std::ifstream file(proc + "/" + pid + "/stat");
                if (!file)
                    continue;
                string raw;
                std::getline(file, raw, '\0');
                auto l = raw.find('('), r = raw.rfind(')');
                if (l == string::npos || r == string::npos || r <= l + 1)
                    continue;
                string name = raw.substr(l + 1, r - l - 1);
                for (auto& c : name)
                    if (c < ' ' || c > '~')
                        c = '?';
                std::istringstream cols(raw.substr(r + 1));
                char state;
                cols >> state;
                long long v[25] = {};
                for (int k = 4; k <= 24; k++)
                    cols >> v[k];
                if (!cols || v[24] <= 0 || state == 'Z')
                    continue;
                string id = pid + "/" + std::to_string(v[22]);
                U64 tick = v[14] + v[15];
                ticks[id] = tick;
                auto& a = groups[name];
                a.name = name;
                a.mib += v[24] * page;
                a.count++;
                auto old = prevTicks.find(id);
                if (diff && old != prevTicks.end() && tick >= old->second)
                    a.cpu += 100. * (tick - old->second) / diff;
            }
            closedir(dir);
        }
        for (auto& kv : groups)
            s.apps.push_back(kv.second);
        prevTicks.swap(ticks);
        s.order();
        return s;
    }
};

inline Stats simulated(double t) {
    Stats s;
    s.cpu = 39 + 12 * sin(.7 * t) + 7 * sin(.24 * t) + 4 * cos(2.1 * t);
    s.total = 16;
    s.used = 8.3 + 1.2 * sin(.15 * t);
    s.temp = 52 + .25 * s.cpu + std::max(0., 33. * cos(.14 * t + 2.));
    s.down = 1e6 * (10 + 7 * sin(.42 * t) + 2 * sin(.94 * t));
    s.up = 1e6 * (1.3 + .79 * cos(.7 * t));
    s.cores = 12;
    s.uptime = 29077 + t;
    const char* names[] = {
        "firefox",  "blender",      "code",        "steam",   "discord",     "obs",     "spotify",
        "krita",    "kwin_wayland", "plasmashell", "godot",   "dolphin",     "konsole", "pipewire",
        "wolfgrid", "Xwayland",     "wireplumber", "systemd", "dbus-daemon", "sddm",    "bash",
        "kded6",    "kworker",      "baloo",       "pulse",   "zsh"};
    for (int i = 0; i < 26; i++) {
        double ram = 2020 * pow(.783, i) * (1 + .09 * sin(.33 * t + i)) + 6;
        s.apps.push_back(
            {names[i], ram, s.cpu * (.14 + .08 * cos(.95 * t + i)) * pow(.85, i), 1 + (i < 6 ? 8 - i : 0)});
    }
    s.order();
    return s;
}
