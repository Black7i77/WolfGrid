#include "../src/control.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
#include <cmath>
namespace fs = std::filesystem;
static void writeTo(fs::path path, const string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path) << text;
}
static void process(fs::path dir, int pid, string name, int age, int ticks, int pages) {
    std::ostringstream s;
    s << pid << " (" << name << ") R";
    for (int i = 4; i <= 24; i++)
        s << " " << (i == 14 ? ticks : i == 22 ? age : i == 24 ? pages : 0);
    writeTo(dir / std::to_string(pid) / "stat", s.str());
}
int main() {
    char tmp[] = "/tmp/wolfgrid-fixture-XXXXXX";
    auto root = fs::path(mkdtemp(tmp));
    fs::path proc = root / "proc", sys = root / "sys";
    writeTo(proc / "meminfo", "MemAvailable: 262144 kB\nMemTotal: 1048576 kB\n");
    writeTo(proc / "uptime", "556.1 492\n");
    writeTo(proc / "stat", "cpu 100 0 100 500 100 0 0 0 20 0\ncpu0 1 1\ncpu1 1 1\n");
    writeTo(proc / "net/dev", "lo: 100 1 2 3 4 5 6 7 200\neth0: 100 1 2 3 4 5 6 7 500\n");
    writeTo(sys / "class/hwmon/hwmon0/name", "coretemp\n");
    writeTo(sys / "class/hwmon/hwmon0/temp1_input", "72800\n");
    writeTo(sys / "class/hwmon/hwmon0/temp2_input", "83100\n");
    writeTo(sys / "class/hwmon/hwmon1/name", "unrelated\n");
    writeTo(sys / "class/hwmon/hwmon1/temp1_input", "102000\n");
    process(proc, 2, "app ) (test", 18, 100, 2000);
    process(proc, 3, "app ) (test", 19, 100, 500);
    process(proc, 4, "dormant", 13, 100, 0);
    Monitor m(proc, sys);
    auto a = m.sample(0);
    assert(a.cpu < 0 && a.down < 0 && a.up < 0 && a.cores == 2 && a.total == 1 && a.used == .75);
    assert(a.temp == 83.1 && a.apps.size() == 1 && a.apps[0].count == 2);
    assert(a.apps[0].name == "app ) (test" && a.apps[0].mib == 2500 * sysconf(_SC_PAGESIZE) / 1048576.);
    writeTo(proc / "stat", "cpu 130 0 120 640 110 0 0 0 25 0\n");
    writeTo(proc / "net/dev", "lo: 4000 1 2 3 4 5 6 7 5000\neth0: 2100 1 2 3 4 5 6 7 1100\n");
    process(proc, 2, "app ) (test", 18, 125, 2100);
    process(proc, 3, "app ) (test", 49, 150, 100);
    auto b = m.sample(2);
    assert(b.cpu == 25 && b.down == 1000 && b.up == 300 && b.apps[0].cpu == 12.5);
    writeTo(proc / "net/dev", "eth0: 1 1 2 3 4 5 6 7 1\n");
    fs::remove_all(sys);
    fs::remove_all(proc / "2");
    auto c = m.sample(3);
    assert(c.temp < 0 && c.down == 0 && c.up == 0 && c.apps[0].count == 1);
    fs::remove_all(root);
    Control ctl;
    ctl.resetData(true);
    ctl.update(0, 0, 1.6f);
    assert(ctl.ordered().size() == 24);
    ctl.perform(SELECT, nullptr);
    ctl.update(.1, .1, 1.6f);
    assert(ctl.selected == 0 && ctl.city.sites[0].app.name == "firefox");
    ctl.perform(PAUSE, nullptr);
    float before = ctl.t;
    ctl.update(1.5, .15, 1.6f);
    assert(ctl.t == before);
    ctl.perform(PAUSE, nullptr);
    ctl.perform(AERIAL, nullptr);
    assert(ctl.selected == -1 && ctl.mode == AERIAL);
    ctl.perform(TOUR, nullptr);
    ctl.update(2, .1, 1.6f);
    assert(ctl.t > before && ctl.mode == TOUR);
    ctl.zoom(1);
    assert(ctl.mode == 0);
    ctl.perform(LIST, nullptr);
    assert(ctl.list);
    ctl.perform(HELP, nullptr);
    assert(ctl.help && !ctl.list);
    ctl.perform(DISMISS, nullptr);
    assert(!ctl.help && !ctl.list);
    Stats cold = simulated(0), hot = simulated(29);
    ctl.city.update(cold, 0, 0, -1, true);
    assert(ctl.city.heat == 0 && ctl.city.flow > 0);
    hot.down = hot.up = 0;
    ctl.city.update(hot, 29, 0, -1, true);
    assert(ctl.city.heat == 1 && ctl.city.flow == 0);
    ctl.city.assign(cold, true);
    std::swap(cold.apps[0], cold.apps[1]);
    ctl.city.assign(cold, false);
    assert(ctl.city.sites[0].app.name == "firefox");
    puts("Passed monitor fixtures, process churn, camera modes, pause, traffic and heat checks.");
}
