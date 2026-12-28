// The whole of Orbita on a Mac: its real loop, with the screen, the controller and the console's files
// simulated. Presses buttons, checks what follows and keeps pictures. tools/run/run.sh builds and starts it.
#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBTT_STATIC
#define STB_IMAGE_STATIC
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <sqlite3.h>
#include <ft2build.h>
#include "stb_image_write.h"
typedef int pthread_barrier_t, pthread_barrierattr_t; // macOS has none
#include <orbis/CommonDialog.h>
#include <orbis/Http.h>
#include <orbis/ImeDialog.h>
#include <orbis/Net.h>
#include <orbis/Pad.h>
extern "C" {
#include <orbis/Rtc.h>
}
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>

// ---- the console's files: PACKAGE is /app0, FONTS its fonts, everything else is under ROOT
static std::string onMac(const char *p) {
    const std::string s = p, sandbox = "/mnt/sandbox/pfsmnt/IFPS00001-app0/";
    if (!s.compare(0, 6, "/app0/")) return PACKAGE "/" + s.substr(6);
    if (!s.compare(0, sandbox.size(), sandbox)) return PACKAGE "/" + s.substr(sandbox.size());
    if (!s.compare(0, 21, "/preinst/common/font/")) return FONTS "/" + s.substr(21);
    return !s.compare(0, 7, "/Users/") || !s.compare(0, 9, "/private/") ? s : ROOT + s;
}
static std::atomic<int> discMs{0}; // how much longer than here a big picture takes, on the console's disc and processor
static const char *slowly(const char *p) {
    if (discMs && strstr(p, "/pic1.png")) ::usleep(discMs * 1000);
    return p;
}
static std::string launched, left; // what was started, and how Orbita ended
static bool wentBack;              // into the sandbox, before it ended
// For a film time does not pass by itself: every picture takes 1/60 s, however long it took to draw.
static FILE *film;
static bool marked; // before every picture goes a Mark: for whoever puts words and sound to it
static std::atomic<int64_t> filmTime{0};
#define fopen(p, m) fopen(onMac(slowly(p)).c_str(), m)
#define open(p, ...) open(onMac(p).c_str(), __VA_ARGS__)
#define access(p, m) access(onMac(p).c_str(), m)
#define unlink(p) unlink(onMac(p).c_str())
#define opendir(p) opendir(onMac(p).c_str())
#define mkdir(p, m) mkdir(onMac(p).c_str(), m)
#define rename(a, b) rename(onMac(a).c_str(), onMac(b).c_str())
#define volatile(...) (r = 0, failed = 0) // the two system calls of system.h and games.h always work here
#define asm
#define main orbita_main
#include "../../ps4/main.cpp"
#undef main
#undef volatile
#undef asm
#undef fopen
#undef open
#undef access

bool Scene2D::InitFont(FT_Face *f, const char *path, int) {
    FT_Face x = new FT_FaceRec();
    FILE *in = fopen(onMac(path).c_str(), "rb");
    if (!in) return false;
    x->file.resize(16 << 20);
    x->file.resize(fread(x->file.data(), 1, x->file.size(), in));
    fclose(in);
    if (!stbtt_InitFont(&x->font, x->file.data(), stbtt_GetFontOffsetForIndex(x->file.data(), 0))) return false;
    return *f = x, true;
}

// ---- the console
static std::atomic<unsigned> held{0};
static uint32_t script(); // of a film
#if defined(WITH_DCORD) && !defined(STAND_IN)
extern "C" uint32_t *host_front(void);
extern "C" int host_flips(void);
extern "C" uint32_t host_buttons(void) { return held; }
#else
#ifdef STAND_IN // a film with Dcord: something else draws its part, while the marks say "inside"
static std::atomic<int64_t> insideUntil{0};
namespace dcord {
void show(const Host &) { insideUntil = filmTime + 200000; }
bool shown() { return filmTime < insideUntil; }
void hide() {}
Now now() { Now n; return n.started = n.call = insideUntil > 0, n; }
}
#endif
static uint32_t *pictures[16], *front;
static std::atomic<int> flips{0};
static int64_t due;
static int64_t us() { timespec t; clock_gettime(CLOCK_UPTIME_RAW, &t); return t.tv_sec * 1000000ll + t.tv_nsec / 1000; }
static uint32_t *host_front() { return front; }
static int host_flips() { return flips; }
extern "C" {
int sceVideoOutOpen(OrbisUserServiceUserId, int, int, const void *) { return 1; }
int sceVideoOutRegisterBuffers(int, int first, void *const *b, int n, const OrbisVideoOutBufferAttribute *) {
    for (int i = 0; i < n; i++) pictures[first + i] = (uint32_t *)b[i];
    return 0;
}
static pthread_t drawing;
struct Mark { char what[4]; uint32_t buttons, sounds, inside; }; // sounds: a bit for each of sfx::Sound; inside: Dcord has the screen
static void filmUntil(int64_t t) { // the picture on the screen, again for every 1/60 s until then; no faster than the real clock
    static int64_t last = 0;
    for (; filmTime < t; filmTime += 16667) {
        if (marked && front) {
            Mark m = {{'O', 'R', 'B', '1'}, script(), 0, dcord::shown()};
            for (auto &v : sfx::voice)
                if (v.sound != sfx::NONE) m.sounds |= 1u << v.sound, v.sound = sfx::NONE;
            fwrite(&m, sizeof m, 1, film);
        }
        if (front) fwrite(front, 4, 1920 * 1080, film);
        while (us() - last < 16667) usleep(500);
        last = us();
    }
}
int sceVideoOutSubmitFlip(int, int i, uint32_t, int64_t) {
    if (film) return drawing = pthread_self(), filmUntil(filmTime + 16667), front = pictures[i], flips++, 0;
    const int64_t t = us();
    return front = pictures[i], due = t - t % 16667 + 16667, flips++, 0;
}
int sceVideoOutIsFlipPending(int) { return !film && us() < due; }
int sceKernelUsleep(unsigned n) {
    static thread_local int64_t owed = 0;
    if (!film || !drawing || !pthread_equal(drawing, pthread_self())) return usleep(n);
    for (owed += n; owed >= 16667; owed -= 16667) filmUntil(filmTime + 16667);
    return 0;
}
int sceAudioOutInit(void) { return 0; }
int sceAudioOutOpen(int, int, int, uint32_t, uint32_t, uint32_t) { return marked ? -1 : 1; } // without a port the sounds wait for the marks
int sceAudioOutOutput(int, const void *) { return usleep(5333); }
int sceAudioOutClose(int) { return 0; }
int sceSystemServiceParamGetInt(int, int *v) { return *v = 1, 0; }
int sceUserServiceInitialize(void *) { return 0; }
int sceUserServiceGetInitialUser(int *u) { return *u = 1, 0; }
int scePadInit(void) { return 0; }
int scePadOpen(int, int, int, void *) { return 1; }
static std::string uninstalled;
static int appInit() { return 0; }
static int appRemove(const char *id) { return uninstalled += id, 0; }
int sceKernelDlsym(int, const char *name, void **at) { // of the libraries it looks into, only the one that uninstalls
    if (!strcmp(name, "sceAppInstUtilInitialize")) return *at = (void *)appInit, 0;
    if (!strcmp(name, "sceAppInstUtilAppUnInstall")) return *at = (void *)appRemove, 0;
    return -1;
}
int sceNetInit(void) { return 0; }
}
#endif
extern "C" {
uint64_t sceKernelGetProcessTime(void) {
    if (film) return filmTime + 1000000;
    timespec t; clock_gettime(CLOCK_UPTIME_RAW, &t); return t.tv_sec * 1000000ull + t.tv_nsec / 1000; }
int sceRtcGetCurrentClockLocalTime(TimeTable *t) { // only a film shows the time
    if (!film) return -1;
    const time_t now = ::time(0);
    tm l;
    localtime_r(&now, &l);
    t->year = l.tm_year + 1900, t->month = l.tm_mon + 1, t->day = l.tm_mday, t->hour = l.tm_hour, t->minute = l.tm_min;
    return 0;
}
int scePadReadState(int, OrbisPadData *d) {
    memset(d, 0, sizeof *d);
    d->buttons = film ? script() : held.load(), d->connected = 1, d->leftStick = {128, 128};
    return 0;
}
int sceSystemServiceLoadExec(const char *how, const char **) { return wentBack = jailed, left = how, 0; } // it only asks, and comes back
static void *service(void *) { // behind the PS button: it lives as long as the flag is there (ps4/daemon.cpp)
    while (::access(onMac(FLAG).c_str(), F_OK) == 0) {
        if (FILE *f = ::fopen(onMac(BEAT).c_str(), "w")) fprintf(f, "%lld\n", (long long)time(0)), fclose(f);
        ::usleep(1000000);
    }
    return 0;
}
static std::atomic<int> asked{0}; // each "no" is a line of the console's serial log, 12 ms long, and who asks waits for it
int sceLncUtilGetAppId(const char *) { return asked++, -1; }
int sceLncUtilLaunchApp(const char *id, const char **, LncAppParam *) {
    pthread_t t;
    if (!strcmp(id, DAEMON_ID)) return pthread_create(&t, 0, service, 0), 1;
    return launched = id, 1;
}
}

// ---- what a person does
static bool ok = true;
static void check(const char *what, bool good) { printf("%s %s\n", good ? "OK  " : "FAIL", what), fflush(stdout), ok &= good; }
static void press(unsigned b, int then = 350) { held = b, usleep(60000), held = 0, usleep(then * 1000); }
static void picture(const char *name) {
    static uint32_t rgb[1920 * 1080];
    const uint32_t *p = host_front();
    for (int i = 0; i < 1920 * 1080; i++) rgb[i] = (p[i] >> 16 & 255) | (p[i] & 0xff00) | (p[i] & 255) << 16 | 0xff000000;
    stbi_write_png((std::string(OUT) + "/" + name + ".png").c_str(), 1920, 1080, 4, rgb, 1920 * 4);
}
static int bright() { // how much light is on the screen, 0..255
    uint64_t n = 0;
    const uint32_t *p = host_front();
    for (int i = 0; i < 1920 * 1080; i += 7) n += (p[i] >> 8 & 255);
    return (int)(n / (1920 * 1080 / 7));
}
static int64_t detail() { // how sharp the wallpaper is, where nothing else stands
    int64_t n = 0;
    const uint32_t *p = host_front();
    for (int y = 330; y < 640; y += 3)
        for (int x = 1100; x < 1900; x++) n += abs((int)(p[y * 1920 + x] >> 8 & 255) - (int)(p[y * 1920 + x + 1] >> 8 & 255));
    return n;
}
static bool until(std::function<bool()> what, int ms) {
    for (int i = 0; i < ms && !what(); i++) usleep(1000);
    return what();
}
static bool there(const char *path) { return ::access(onMac(path).c_str(), F_OK) == 0; }
enum { CROSS = 0x4000, CIRCLE = 0x2000, OPTIONS = 8, UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80, L1 = 0x400, R1 = 0x800 };

// The film: what is pressed and when, in seconds.
struct Step { float at; uint32_t button; float hold; };
static std::vector<Step> steps = {{4.0f, RIGHT, .08f}, {4.8f, RIGHT, .08f}, {6.6f, DOWN, .08f}, {7.6f, RIGHT, .08f}, {8.3f, DOWN, .08f}, {9.0f, LEFT, .08f}, {9.7f, UP, .08f}, {10.4f, UP, .08f},
    {11.4f, OPTIONS, .08f}, {12.4f, DOWN, .08f}, {12.9f, DOWN, .08f}, {13.4f, UP, .08f}, {14.0f, CIRCLE, .08f}, {14.8f, UP, .08f}, {15.4f, RIGHT, .08f}, {16.0f, CROSS, .12f}, {18.0f, R1, .08f},
    {20.0f, UP, .08f}, {20.5f, RIGHT, .08f}, {21.1f, RIGHT, .08f}, {21.9f, CROSS, .12f}, {23.0f, DOWN, .08f}, {23.6f, CIRCLE, .08f}, {24.4f, DOWN, .08f}, {25.0f, L1, .08f}, {25.8f, L1, .08f}, {28.0f, CROSS, .12f}};
static uint32_t script() {
    const float now = filmTime / 1e6f;
    for (const Step &s : steps)
        if (now >= s.at && now < s.at + s.hold) return s.button;
    return 0;
}
static float readSteps(const char *path) { // "12.5 DOWN" a line; other words are for whoever puts the film together, and END ends it
    static const std::map<std::string, uint32_t> names = {{"CROSS", CROSS}, {"CIRCLE", CIRCLE}, {"OPTIONS", OPTIONS}, {"UP", UP}, {"RIGHT", RIGHT}, {"DOWN", DOWN}, {"LEFT", LEFT}, {"L1", L1}, {"R1", R1}};
    std::ifstream in(path);
    std::string line, what;
    float at = 0, end = 30;
    for (steps.clear(); std::getline(in, line);) {
        std::istringstream words(line);
        if (!(words >> at >> what)) continue;
        if (names.count(what)) steps.push_back({at, names.at(what), what == "CROSS" ? .12f : .08f});
        if (what == "END") end = at;
    }
    return end;
}

int main(int argc, char **argv) {
    if (argc > 2) { // run film <file> [steps]: raw pictures, 60 a second; with a file of steps, those, and a Mark before every picture
        const float end = argc > 3 ? readSteps(argv[3]) : 30;
        marked = argc > 3, film = fopen(argv[2], "wb");
        pthread_t t;
        pthread_attr_t a;
        pthread_attr_init(&a), pthread_attr_setstacksize(&a, 8 << 20);
        pthread_create(&t, &a, [](void *) -> void * { return orbita_main(), nullptr; }, 0);
        while (filmTime < end * 1e6f) usleep(10000);
        printf("film: %d pictures\n", (int)(filmTime / 16667)), fflush(stdout), _exit(0);
    }
    if (argc > 1) { // a crash: it has to end at once, with the place written down (run.sh looks at both)
        mkdir("/data", 0755), guard::start();
        *(volatile int *)16 = 1;
        return 0;
    }
    // Where titles belong, by what the console says of them (category and content id as on a real one).
    struct { const char *id, *category, *content; int place; } known[] = {
        {"CUSA00419", "gd", "UP1004-CUSA00419_00-GTAVDIGITALDOWNL", GAMES}, {"CUSA00265", "gp", "EP4433-CUSA00265_00-MINECRAFTPS40000", GAMES},
        {"CUSA01780", "gpn", "EP4950-CUSA01780_00-0000000000000000", MEDIA}, {"CUSA02644", "gpe", "EP8805-CUSA02644_00-20150410XCRUNCHY", MEDIA},
        {"CUSA02464", "gpe", "EP9000-CUSA02464_00-PSACCESSAPP00000", MEDIA}, {"CUSA09999", "gdO", "UP9000-CUSA09999_00-0000000000000000", GAMES},
        {"SCUS00000", "gd", "UP9000-SCUS00000_00-SCUS00000PSXFPKG", GAMES}, {"NPXS20001", "gde", "IP9100-NPXS20001_00-0000000000000000", MEDIA},
        {"NPXS39041", "gde", "IV0002-NPXS39041_00-STOREUPD00000000", HOMEBREW}, {"PKGI13337", "gd", "ED1633-PKGI13337_00-0000000000000000", HOMEBREW},
        {"SSNE10000", "gde", "UP0001-SSNE10000_00-0000000000000001", HOMEBREW}, {"SMOB00064", "gd", "IV0000-SMOB00064_00-SUPERMARIO64ORBS", HOMEBREW},
        {"APOL00004", "gde", "IV0000-APOL00004_00-APOLLO0000000PS4", HOMEBREW}, {DCORD_ID, "", "", MEDIA}};
    bool right = true;
    for (auto &k : known)
        if (foundPlace(k.id, k.category, k.content) != k.place) right = false, printf("     %s is put in %s\n", k.id, tabName(foundPlace(k.id, k.category, k.content)));
    check("games, apps and homebrew are told apart", right);
    pthread_t t;
    pthread_attr_t a;
    pthread_attr_init(&a), pthread_attr_setstacksize(&a, 8 << 20);
    pthread_create(&t, &a, [](void *) -> void * { return orbita_main(), nullptr; }, 0);
    check("the home screen comes", until([] { return host_flips() > 3 && bright() > 3; }, 20000));
    usleep(1800000), picture("run-home");
    held = RIGHT, usleep(60000), held = 0, usleep(20000), picture("run-light"), usleep(700000);
    press(DOWN, 1200), picture("run-play");
    { // at rest the lights go round the outline and nothing else changes
        static uint32_t was[1920 * 1080];
        const std::vector<ui::Area> around = ui::focus.areas();
        memcpy(was, host_front(), sizeof was);
        const int still = host_flips();
        usleep(1500000);
        const uint32_t *now = host_front();
        int inside = 0, outside = 0;
        for (int i = 0; i < 1920 * 1080; i++)
            if (was[i] != now[i]) {
                bool in = false;
                for (auto &r : around) in |= i % 1920 >= r.x0 && i % 1920 < r.x1 && i / 1920 >= r.y0 && i / 1920 < r.y1;
                (in ? inside : outside)++;
            }
        printf("     at rest: %d pixels changed around the focus, %d elsewhere, %d pictures in 1.5 s\n", inside, outside, host_flips() - still);
        check("at rest only the light on the outline moves", inside > 50 && !outside);
    }
    { // The wallpaper of the next title, with a disc as slow as the console's: how long until it is the sharp one?
        press(UP, 600), press(LEFT, 1500), press(LEFT, 1500);
        discMs = 400, usleep(2500000);
        int64_t whole[4];
        int took[4], worst = 0;
        for (int k = 0; k < 4; k++) { // there and back, then on: every picture has been read ahead, or was the last one
            static uint32_t was[800 * 310];
            const unsigned way[4] = {RIGHT, LEFT, RIGHT, RIGHT};
            std::vector<std::pair<int, int64_t>> seen;
            held = way[k];
            const int64_t from = sceKernelGetProcessTime();
            for (int ms = 0; ms < 2200; ms = (int)((sceKernelGetProcessTime() - from) / 1000)) {
                if (ms > 60) held = 0;
                seen.push_back({ms, detail()}), usleep(10000);
            }
            whole[k] = seen.back().second, took[k] = 0;
            for (auto &s : seen)
                if (llabs(s.second - whole[k]) > whole[k] / 20) took[k] = s.first;
            worst = std::max(worst, took[k]);
        }
        usleep(2500000); // faster than pictures can be read: the small copy
        for (int i = 0; i < 3; i++) press(LEFT, 90);
        for (int i = 0; i < 3; i++) press(RIGHT, 40);
        usleep(330000), picture("run-soft"), usleep(900000);
        discMs = 0;
        printf("     the sharp wallpaper is there %d, %d, %d and %d ms after the button\n", took[0], took[1], took[2], took[3]);
        check("a step to the next title does not wait for its picture", worst < 700);
        press(LEFT, 700), press(DOWN, 1200);
    }
    // L1 and R1 from Play, through the three tabs
    press(R1, 1500), picture("run-media");
    press(R1, 1500), picture("run-homebrew");
    static uint32_t third[1920 * 1080];
    memcpy(third, host_front(), sizeof third);
    press(R1, 900);
    int moved = 0;
    for (int i = 0; i < 1920 * 1080; i++) moved += (i / 1920 > 320 || i / 1920 < 100) && third[i] != host_front()[i];
    check("there is no fourth tab: nothing happens", !moved);
    press(L1, 900), press(L1, 1500), picture("run-games");
    { // a title goes to another tab, by hand, and that is kept
        press(OPTIONS, 600), picture("run-options");
        for (int i = 0; i < 3; i++) press(DOWN, 120);
        press(CROSS, 500), picture("run-move"), press(DOWN, 200), press(CROSS, 900), picture("run-moved");
        const std::map<std::string, int> chosen = loadPlaces();
        check("a title moves to the tab one chooses", chosen.size() == 1 && chosen.begin()->second == HOMEBREW);
        press(R1, 700), press(R1, 1500), picture("run-homebrew-one");
        press(OPTIONS, 600);
        for (int i = 0; i < 3; i++) press(DOWN, 120);
        press(CROSS, 500), press(DOWN, 150), press(DOWN, 150), press(CROSS, 900);
        check("and back to where Orbita put it", loadPlaces().empty());
        press(L1, 700), press(L1, 1500);
    }
#ifdef WITH_DCORD
    // Dcord: the first tile of Media
    press(R1, 900), press(CROSS, 200);
    check("Dcord takes the screen", until([] { return dcord::shown(); }, 2000) && until([] { return bright() > 12; }, 8000));
    usleep(1500000), picture("run-dcord");
    press(RIGHT, 400), press(CIRCLE, 200);
    check("Circle brings Orbita back", until([] { return !dcord::shown(); }, 2000));
    usleep(1500000), picture("run-back");
    check("its interface is there again", bright() > 3 && launched.empty());
    press(LEFT, 300), press(RIGHT, 500), press(LEFT, 900);
    const int64_t from = sceKernelGetProcessTime();
    press(CROSS, 0);
    check("the second time as well", until([] { return dcord::shown(); }, 2000));
    until([] { return bright() > 12; }, 3000);
    printf("     from the button to Dcord: %.0f ms\n", (sceKernelGetProcessTime() - from) / 1000.0);
    usleep(500000), press(CIRCLE, 1500);
    check("and back", !dcord::shown());
    press(OPTIONS, 600), picture("run-dcord-menu"), press(CIRCLE, 400), press(L1, 900);
#endif
    // a game: the interface goes first, the game starts after it, and here it comes back because we are still open
    const int light = bright();
    press(CROSS, 0);
    check("the game waits for the interface to go", launched.empty());
    check("then it starts", until([] { return !launched.empty(); }, 1500));
    printf("     started: %s, light on the screen %d -> %d\n", launched.c_str(), light, bright());
    check("over its own picture, with all its light", bright() > light);
    check("if it did not take the screen, the interface comes back", until([=] { return bright() <= light + 1; }, 4000));
    usleep(1000000);
    // settings: the music
    press(UP, 600), picture("run-top");
    for (int i = 0; i < 4; i++) press(RIGHT, 200);
    usleep(500000), picture("run-top-settings"), press(CROSS, 700), picture("run-settings");
    const bool music = music::wanted;
    press(DOWN, 200), press(DOWN, 200), press(CROSS, 400);
    check("the music can be turned off, and that is kept", music && !music::wanted && there("/user/data/ifps5_music_off"));
    press(CROSS, 400);
    check("and on", music::wanted && !there("/user/data/ifps5_music_off"));
    { // Customize: every choice shows at once behind the menu, and is kept
        press(DOWN, 200), press(CROSS, 900), picture("run-customize");
        static uint32_t was[1920 * 1080];
        auto differs = [&] { int n = 0; for (int i = 300 * 1920; i < 1000 * 1920; i += 7) n += i % 1920 > 1000 && i % 1920 < 1250 && was[i] != host_front()[i]; return n; };
        auto kept = [](const char *what) { char b[256] = {0}; if (FILE *f = ::fopen(onMac(LOOK_FILE).c_str(), "r")) fread(b, 1, 255, f), fclose(f); return strstr(b, what) != 0; };
        memcpy(was, host_front(), sizeof was), press(CROSS, 1200), picture("run-customize-colour");
        check("one colour behind everything", look::now[look::BACKGROUND] == look::PLAIN && kept("background=1") && differs() > 1000);
        memcpy(was, host_front(), sizeof was), press(DOWN, 200), press(CROSS, 1200);
        check("another colour", kept("colour=1") && differs() > 1000);
        press(DOWN, 200), press(DOWN, 200), press(CROSS, 900), picture("run-customize-purple");
        check("the outline in that colour", kept("outline=1") && ui::shades.outline);
        ::system(("mkdir -p '" + onMac("/data/orbita") + "' && cp '" + onMac("/user/appmeta") + "/CUSA00416/pic1.png' '" + onMac("/data/orbita/wallpaper.png") + "'").c_str());
        for (int i = 0; i < 3; i++) press(UP, 150);
        memcpy(was, host_front(), sizeof was), press(CROSS, 1800), picture("run-customize-own");
        check("the user's own picture", look::now[look::BACKGROUND] == look::OWN && differs() > 1000);
        press(CROSS, 1200), press(DOWN, 150);
        for (int i = 1; i < look::values(look::COLOUR); i++) press(CROSS, 100);
        press(DOWN, 150), press(DOWN, 150), press(CROSS, 900);
        for (int k = 0; k < look::COUNT; k++) ok &= look::now[k] == 0;
        check("round again to how it came", kept("background=0") && kept("colour=0") && kept("outline=0"));
        press(CIRCLE, 900), picture("run-customize-back");
    }
#ifndef WITH_DCORD
    { // a new version was copied: the old one is taken away. A game is not, whoever asks.
        if (FILE *f = ::fopen(onMac(REMOVE).c_str(), "w")) fputs("CUSA00419\nDCPS00001\n", f), fclose(f);
        check("the app that is named in the file is uninstalled", until([] { return !there(REMOVE); }, 6000) && until([] { return there(REMOVE "d.txt"); }, 1000));
        check("and nothing else", uninstalled == "DCPS00001");
    }
#endif
    // the menu of a tile: the outline goes down it and up again
    press(DOWN, 500), press(OPTIONS, 60), picture("run-menu-opens"), usleep(400000);
    for (int i = 0; i < 12; i++) press(i < 6 ? DOWN : UP, 120);
    picture("run-menu"), press(CIRCLE, 1500);
    check("how long the pictures took is written down", there("/data/orbita-frames.txt"));
    press(UP, 400);
    for (int i = 0; i < 4; i++) press(RIGHT, 200);
    // the way to the PS4's own menu
    const bool pinned = there("/user/data/ifps5_redirect");
    press(RIGHT, 300), press(CROSS, 700), press(UP, 200), picture("run-power");
    press(CROSS, 900);
    check("the way to the PS4's menu: the PS button is free and Orbita ends", pinned && !there("/user/data/ifps5_redirect") && left == "exit");
    check("back in its sandbox first", wentBack);
    const int last = host_flips();
    usleep(800000);
    check("and from then on nothing more is drawn", host_flips() == last);
    printf("     the console was asked %d times about single titles\n", asked.load());
    check("it is hardly asked at all: every answer would hold up a picture", asked < 20);
    puts(ok ? "run: ok" : "run: FAILED");
    fflush(stdout), _exit(ok ? 0 : 1);
}
