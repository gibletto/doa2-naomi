// MiSTer_DOA2: Main_MiSTer with a loop that runs the ARM build of Dead or
// Alive 2 under the user's Pinedra core, loaded as "DOA2 Pinedra" (an .mgl's
// setname). It keeps the OSD and the pads (passed to the game through shared
// memory) and goes back to the menu core when the game ends.

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/kd.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "cfg.h"
#include "file_io.h"
#include "fpga_io.h"
#include "frame_timer.h"
#include "input.h"
#include "menu.h"
#include "offload.h"
#include "osd.h"
#include "user_io.h"
#include "video.h"
#include "support.h"
#include "doa2_joy_shm.h"

const char *version = "$VER:" VDATE;

volatile sig_atomic_t g_child_pid = -1;
void doa2_release_console();

namespace {

constexpr const char *kCoreName = "DOA2 Pinedra";
constexpr const char *kHome     = "/media/fat/games/doa2";
constexpr const char *kGame     = "/media/fat/games/doa2/doa2-pinedra";
constexpr const char *kTestRun  = "/tmp/doa2-run";      // a test binary's path, in the game's place until the next boot
constexpr const char *kLogDir   = "/media/fat/games/doa2/logs";
constexpr const char *kLog      = "/media/fat/games/doa2/logs/wrapper.log";
constexpr const char *kRunLog   = "/media/fat/games/doa2/logs/last-run.log";
constexpr const char *kPrevLog  = "/media/fat/games/doa2/logs/prev-run.log";

FILE *g_log;
DOA2_JOY_SHM *g_joy;
volatile sig_atomic_t g_signal;
int g_vt_fd = -1;

// doa2.cfg's "log = off" (or env.txt's DOA2_LOG=off or 0): no logs written, the old ones left as they are. The
// words the game takes for off (start.c's config_flag): off, no, false or 0, in any case
bool value_off(const char *v)
{
	while (*v == ' ' || *v == '\t') v++;
	size_t n = strcspn(v, " \t\r\n#");
	for (const char *w : {"off", "no", "false", "0"})
		if (n == strlen(w) && !strncasecmp(v, w, n)) return true;
	return false;
}

bool logs_off()
{
	char line[256];
	bool off = false;
	FILE *f = fopen("/media/fat/games/doa2/doa2.cfg", "re");
	while (f && fgets(line, sizeof line, f))
	{
		char *k = line;
		while (*k == ' ' || *k == '\t') k++;
		if (strncmp(k, "log", 3)) continue;
		k += 3;
		while (*k == ' ' || *k == '\t') k++;
		if (*k == '=') off = value_off(k + 1);
	}
	if (f) fclose(f);
	f = fopen("/media/fat/games/doa2/env.txt", "re");
	while (f && fgets(line, sizeof line, f))
		if (!strncmp(line, "DOA2_LOG=", 9)) off = value_off(line + 9);
	if (f) fclose(f);
	return off;
}

void logf(const char *fmt, ...)
{
	if (!g_log) return;
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	fprintf(g_log, "[%ld.%03ld] ", (long)ts.tv_sec, ts.tv_nsec / 1000000);
	va_list ap;
	va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	va_end(ap);
	fputc('\n', g_log);
	fflush(g_log);
}

void on_signal(int sig)
{
	g_signal = sig;
	pid_t child = (pid_t)g_child_pid;
	if (child > 0) kill(child, SIGTERM);
}

// keep fbcon from drawing into fb0, where the game puts its frames
void acquire_console()
{
	int fd = open("/dev/tty0", O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (fd < 0) return;
	int mode;
	if (ioctl(fd, KDGETMODE, &mode))
	{
		logf("KDGETMODE failed: %s", strerror(errno));
		close(fd);
		return;
	}
	// A VT already in graphics mode belongs to the program that set it.
	if (mode != KD_TEXT)
	{
		close(fd);
		return;
	}
	if (ioctl(fd, KDSETMODE, KD_GRAPHICS))
	{
		logf("KD_GRAPHICS failed: %s", strerror(errno));
		close(fd);
		return;
	}
	g_vt_fd = fd;
}

void joy_open()
{
	int fd = open(DOA2_JOY_SHM_PATH, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	if (fd < 0) return;
	if (ftruncate(fd, sizeof(DOA2_JOY_SHM)) == 0)
	{
		void *p = mmap(nullptr, sizeof(DOA2_JOY_SHM), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		if (p != MAP_FAILED) g_joy = (DOA2_JOY_SHM *)p;
	}
	close(fd);
	if (!g_joy) return;
	memset(g_joy, 0, sizeof(*g_joy));
	g_joy->magic = DOA2_JOY_SHM_MAGIC;
	g_joy->version = DOA2_JOY_SHM_VERSION;
}

// The OSD asks for the game's own buttons, in this order (bits 4 to 11), in place of the names Pinedra's core gives
// (A B X Y L R Select Start and the rest): Main_MiSTer's override, as an MRA's <buttons names>. A pad not defined yet
// takes them from its menu map: Y Free, X Punch, A Kick, Select the coin. Their maps have their own name.
char g_buttons[]  = "Free,Punch,Kick,Coin,Start,Test,Service,Pause";
char g_defaults[] = "Y,X,A,Select,Start,,,";
constexpr const char *kMapName = "DOA2 Buttons";

// the game's order but Start before Coin
uint32_t pinedra_to_doa2(uint32_t m)
{
	return (m & 0xE7Fu) | (m >> 1 & 0x80) | (m << 1 & 0x100);
}

// The user's Pinedra Config settings (pinedra/settings/all.cfg) that Pinedra's
// settings.sh gives its games: the CRT visible area and the logo, to the driver
// through its environment, and the size the game opens at for that area.
void pinedra_settings()
{
	int area = 0;
	bool splash = true;
	FILE *f = fopen("/media/fat/pinedra/settings/all.cfg", "re");
	if (f)
	{
		char line[128];
		while (fgets(line, sizeof(line), f))
		{
			int v;
			if (sscanf(line, "crt_area=%d", &v) == 1 && v >= 50 && v <= 99) area = v;
			else if (!strncmp(line, "splash=0", 8)) splash = false;
		}
		fclose(f);
	}
	// MiSTer's main restarts itself with its environment as each core loads, so a setting taken back must be
	// cleared here too, or an old area would last until a reboot
	if (area)
	{
		char v[16];
		snprintf(v, sizeof(v), "%d", area);
		setenv("PND_SAFE", v, 1);
		snprintf(v, sizeof(v), "%dx%d", ((640 * area + 50) / 100) & ~1, ((480 * area + 50) / 100) & ~1);
		setenv("DOA2_PND_SIZE", v, 1);
	}
	else
	{
		unsetenv("PND_SAFE");
		unsetenv("DOA2_PND_SIZE");
	}
	if (!splash) setenv("PND_SPLASH", "0", 1);
	else unsetenv("PND_SPLASH");
	logf("pinedra: area %d, logo %d", area, splash);
}

void joy_close()
{
	if (g_joy) munmap(g_joy, sizeof(DOA2_JOY_SHM));
	g_joy = nullptr;
	unlink(DOA2_JOY_SHM_PATH);
}

[[noreturn]] void back_to_menu()
{
	logf("back to menu");
	doa2_release_console();
	joy_close();
	input_switch(0);
	sync();
	if (fpga_load_rbf_no_restart("menu.rbf"))
	{
		logf("menu.rbf failed to load");
		reboot(1);
	}
	const char *menu = getFullPath("MiSTer");
	if (g_log) fclose(g_log);
	execl(menu, menu, "menu.rbf", "", nullptr);
	reboot(1);
	for (;;) pause();
}

// msg: up to four lines
[[noreturn]] void fail(const char *msg, unsigned seconds = 5)
{
	logf("error: %s", msg);
	OsdSetTitle(kCoreName, 0);
	OsdSetSize(8);
	OsdEnable(0);
	for (int i = 0; i < 8; i++) OsdWrite(i, "", 0, 0);
	OsdWrite(1, " Dead or Alive 2", 0, 0);
	char line[64];
	for (int row = 3; *msg && row < 7; row++)
	{
		size_t n = strcspn(msg, "\n");
		snprintf(line, sizeof(line), "%.*s", (int)n, msg);
		OsdWrite(row, line, 0, 0);
		msg += n + (msg[n] == '\n');
	}
	OsdUpdate();
	sleep(seconds);
	OsdDisable();
	back_to_menu();
}

// A test at another clock of the core's (bits 67:66 of its options: 133, 120, 109 or 100 MHz), by a number in a file that
// lasts until the next boot: for this start only, in memory, nothing saved. The change resets the core
constexpr const char *kTestClock = "/tmp/doa2-core-mhz";

void test_clock()
{
	int mhz = 0;
	FILE *f = fopen(kTestClock, "r");
	if (!f) return;
	if (fscanf(f, "%d", &mhz) != 1) mhz = 0;
	fclose(f);
	int code = mhz == 133 ? 0 : mhz == 120 ? 1 : mhz == 109 ? 2 : mhz == 100 ? 3 : -1;
	if (code < 0) return;
	logf("the core at %d MHz for this start (it was option %u)", mhz, user_io_status_get("[67:66]"));
	user_io_status_set("[67:66]", code);
	usleep(500000);
}

uint64_t now_ms()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// The set being read, half a minute for a 7z, shown as Main's ProgressMessage shows a load: the name and a bar, here with
// the size. How far it is comes from the system, the game's place in the file it has open. Drawn again each second, or the
// message's own timeout hides it.
struct load_t
{
	enum { WAITS, READS, READ } state;
	char at[32], fd[16], name[28];	// the process that has the set open: the game, which its launcher started
	uint64_t done, total;		// bytes
	int step;
	uint64_t looked, drawn;
} g_load;

bool load_name(const char *at, const char *fd, char *name, size_t size)
{
	char path[64], file[512];
	snprintf(path, sizeof(path), "%s/fd/%s", at, fd);
	ssize_t n = readlink(path, file, sizeof(file) - 1);
	if (n <= 0) return false;
	file[n] = 0;
	const char *base = strrchr(file, '/'), *dot = strrchr(file, '.');
	if (!base || !dot || (strcasecmp(dot, ".7z") && strcasecmp(dot, ".zip"))) return false;
	snprintf(name, size, "%.*s", (int)size - 1, base + 1);
	return true;
}

// the launcher's process, or one it started, with the set open
bool load_find(pid_t pid)
{
	DIR *procs = opendir("/proc");
	bool found = false;
	while (dirent *p = procs && !found ? readdir(procs) : nullptr)
	{
		if (!isdigit((unsigned char)p->d_name[0])) continue;
		char path[64], line[256] = {};
		int parent = 0;
		snprintf(path, sizeof(path), "/proc/%.10s/stat", p->d_name);
		FILE *f = fopen(path, "re");
		if (!f) continue;
		if (fgets(line, sizeof(line), f) && strrchr(line, ')')) sscanf(strrchr(line, ')') + 1, " %*c %d", &parent);
		fclose(f);
		if (parent != pid && atoi(p->d_name) != pid) continue;
		snprintf(g_load.at, sizeof(g_load.at), "/proc/%.10s", p->d_name);
		snprintf(path, sizeof(path), "%s/fd", g_load.at);
		DIR *fds = opendir(path);
		while (dirent *d = fds && !found ? readdir(fds) : nullptr)
		{
			if (!load_name(g_load.at, d->d_name, g_load.name, sizeof(g_load.name))) continue;
			snprintf(g_load.fd, sizeof(g_load.fd), "%.10s", d->d_name);
			found = true;
		}
		if (fds) closedir(fds);
	}
	if (procs) closedir(procs);
	return found;
}

// looks again how far it is; READ once the file is closed, or the game has begun without being seen to read one
void load_look(pid_t pid)
{
	if (g_load.state == load_t::WAITS)
	{
		if (g_joy && g_joy->set_state) g_load.state = load_t::READ;
		else if (load_find(pid)) g_load.state = load_t::READS;
	}
	if (g_load.state != load_t::READS) return;
	char path[64], name[28];
	struct stat st;
	unsigned long long pos = 0;
	snprintf(path, sizeof(path), "%s/fd/%s", g_load.at, g_load.fd);
	if (!load_name(g_load.at, g_load.fd, name, sizeof(name)) || stat(path, &st))
	{
		g_load.state = load_t::READ;
		g_load.done = g_load.total;
		return;
	}
	g_load.total = st.st_size;
	snprintf(path, sizeof(path), "%s/fdinfo/%s", g_load.at, g_load.fd);
	FILE *f = fopen(path, "re");
	if (!f) return;
	// an archive's list is at its end, and is read first: that jump isn't how far it is
	if (fscanf(f, "pos: %llu", &pos) == 1 && pos > g_load.done && pos - g_load.done < g_load.total / 4) g_load.done = pos;
	fclose(f);
}

const int kLoadCells = 27, kLoadParts = 6, kLoadSteps = kLoadCells * kLoadParts - 1;

void load_text(char *text, size_t size)
{
	static const char glyph[kLoadParts] = { '\x8C', '\x8E', '\x8F', '\x90', '\x91', '\x7F' };
	char bar[kLoadCells + 1] = {};
	int full = g_load.step / kLoadParts;
	for (int i = 0; i <= full; i++) bar[i] = i < full ? '\x7F' : glyph[g_load.step % kLoadParts];
	snprintf(text, size, "\n\n %s\n %s\n\n %u of %u MB", g_load.name, bar, (unsigned)(g_load.done >> 20),
		(unsigned)(g_load.total >> 20));
}

void load_show(pid_t pid)
{
	uint64_t now = now_ms();
	if (g_load.state == load_t::READ || now - g_load.looked < 100) return;
	g_load.looked = now;
	load_look(pid);
	if (!g_load.total) return;
	int step = (int)(g_load.done * kLoadSteps / g_load.total);
	bool read = g_load.state == load_t::READ;
	if (!read && g_load.drawn && step == g_load.step && now - g_load.drawn < 1000) return;
	g_load.step = step;
	if (!g_load.drawn || read) logf("%s: %s", g_load.name, read ? "read" : "being read");
	g_load.drawn = now;
	char text[160];
	load_text(text, sizeof(text));
	InfoMessage(text, read ? 500 : 2000, "Loading");
}

// Main's video poll, every 500 ms as user_io_poll runs it: the core's mode read
// and acted on (vsync_adjust, vscale_mode, the filters), and the S-Video and
// composite encoder set for it (vga_mode=svideo or cvbs)
void video_poll()
{
	static uint64_t next;
	static uint32_t width, height;
	uint64_t now = now_ms();
	if (now < next) return;
	next = now + 500;
	video_mode_adjust();
	const VideoInfo &vi = current_video_info;
	if (vi.width == width && vi.height == height) return;
	width = vi.width;
	height = vi.height;
	logf("video %ux%u%s, %.2f Hz, %.3f MHz, vga_mode %s", vi.width, vi.height, vi.interlaced ? "i" : "",
		vi.vtime ? 100000000.0 / vi.vtime : 0.0, vi.ptime ? vi.ctime * 100.0 / vi.ptime : 0.0,
		cfg.vga_mode[0] ? cfg.vga_mode : "rgb");
}

// The port's pause, a line of the OSD's core page: the game stops on the frame it shows (the pad's Pause button does the
// same). Not in netplay, nor on a page of the game's own: the OSD says so instead
char g_pause_label[32] = " Pause";
const char *g_said;          // a message for after the OSD has closed
bool g_restart;              // the run ends to start again

void pause_label()
{
	uint32_t st = g_joy ? g_joy->pause_state : 0;
	const char *l = st == DOA2_PAUSE_PAUSED ? " Resume" : st == DOA2_PAUSE_NET ? " Pause: off in online play" : " Pause";
	if (strcmp(g_pause_label, l)) snprintf(g_pause_label, sizeof(g_pause_label), "%s", l);
}

int pause_act(int, int)
{
	uint32_t st = g_joy ? g_joy->pause_state : 0;
	if (!g_joy) g_said = "\n\n The game can't be paused";
	else if (st == DOA2_PAUSE_NET) g_said = "\n\n No pause in online play";
	else if (st == DOA2_PAUSE_PAGE) g_said = "\n\n The game is stopped already";
	else
	{
		g_said = nullptr;
		g_joy->pause_asked++;
	}
	return MENU_EXTRA_CLOSE;
}

// Netplay, a page of the OSD's: the game does all of it, asked through the shared page, and keeps the settings in its
// doa2.cfg. The lobby and the wait for the other player are its own pages, on the picture. The last code joined with is
// kept here
constexpr const char *kNetCode   = "/media/fat/games/doa2/netcode.txt";
constexpr const char *kCodeChars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
constexpr const char *kDelayNames[] = { "Auto", "Auto (prefer delay)", "Auto (prefer rollback)", "0", "1", "2", "3", "4", "5", "6" };
constexpr uint32_t kDelayChoices = sizeof(kDelayNames) / sizeof(kDelayNames[0]);
constexpr const char *kStats[] = { "None", "Names", "Names, ping", "All" };
constexpr int kCodeLength = 18;      // a code's characters, without its two dashes
char g_net_code[21] = "000000-000000-000000";
bool g_net_editing;
int g_net_cursor;

enum { NROW_NONE, NROW_LOBBY, NROW_HOST, NROW_LAN, NROW_CODE, NROW_MODE, NROW_DELAY, NROW_STATS, NROW_LEAVE };
int g_net_row[16];                   // what each line of the page is: an NROW_*

void code_load()
{
	char line[32] = {};
	FILE *f = fopen(kNetCode, "re");
	if (!f) return;
	bool ok = fgets(line, sizeof(line), f) != nullptr;
	fclose(f);
	line[strcspn(line, "\r\n")] = 0;
	ok = ok && strlen(line) == 20;
	for (int i = 0; ok && i < 20; i++) ok = i == 6 || i == 13 ? line[i] == '-' : strchr(kCodeChars, line[i]) != nullptr;
	if (ok) strcpy(g_net_code, line);
}

void code_save()
{
	FILE *f = fopen(kNetCode, "we");
	if (!f) return;
	fprintf(f, "%s\n", g_net_code);
	fclose(f);
}

void game_ask(int what, int value = 0)
{
	static uint32_t serial;
	if (!g_joy) return;
	serial = (serial + 1) & 0xFFFF;
	__sync_synchronize();
	g_joy->asked = serial << 16 | (uint32_t)what << 8 | (uint8_t)value;
	logf("the OSD asks the game: %d, %d", what, value);
}

void put_line(char *line, const char *left, const char *right)
{
	snprintf(line, 32, " %s", left);
	int n = (int)strlen(line), r = (int)strlen(right);
	if (n + r > 28) r = 28 - n > 0 ? 28 - n : 0;
	while (n < 28 - r) line[n++] = ' ';
	snprintf(line + n, 32 - n, "%.*s", r, right);
}

int net_code_rows(char (*line)[32], menu_page_t *page)
{
	int n = 0, at = 4 + g_net_cursor + g_net_cursor / 6;   // the dashes are places of their own on the line
	page->raw = 1;
	strcpy(line[n++], " The host's code:");
	line[n++][0] = 0;
	snprintf(line[n++], 32, "    %s", g_net_code);
	memset(line[n], ' ', 31);
	line[n][at] = '^';
	line[n++][at + 1] = 0;
	line[n++][0] = 0;
	strcpy(line[n++], " Up, down: letter");
	strcpy(line[n++], " Left, right: move");
	strcpy(line[n++], " A: join   B: back");
	return n;
}

// while a game is found, or one goes on
int net_session_rows(char (*line)[32], menu_page_t *page)
{
	uint32_t st = g_joy->net_state, ping = g_joy->net_ping, way = g_joy->net_way;
	const char *code = (const char *)g_joy->net_code;
	bool playing = (st & 0xFF) == DOA2_NET_PLAYING;
	char v[32];
	int n = 0;
	if (playing)
	{
		strcpy(line[n++], " Playing");
		line[n++][0] = 0;
		snprintf(v, sizeof(v), ping != ~0u ? "%u ms" : "-", (unsigned)ping);
		put_line(line[n++], "Ping:", v);
		put_line(line[n++], "Mode:", st & DOA2_NETF_DELAY ? "Delay" : "Rollback");
		snprintf(v, sizeof(v), st & DOA2_NETF_AUTO ? "%u (auto)" : "%u", (unsigned)(st >> 16 & 0xFF));
		put_line(line[n++], "Input delay:", v);
	}
	else if (way == DOA2_WAY_HOST)
	{
		strcpy(line[n++], " Waiting for the other");
		snprintf(line[n++], 32, " player (UDP port %u)", (unsigned)(g_joy->net_port & 0xFFFF));
		line[n++][0] = 0;
		if (code[0])
		{
			strcpy(line[n++], " Your code:");
			snprintf(line[n++], 32, "    %.20s", code);
		}
		else
		{
			strcpy(line[n++], " On this network, they join");
			strcpy(line[n++], " with \"Join on this network\"");
		}
	}
	else if (way == DOA2_WAY_LAN)
	{
		strcpy(line[n++], " Looking for a game on");
		strcpy(line[n++], " this network");
	}
	else
	{
		strcpy(line[n++], way == DOA2_WAY_LOBBY ? " Connecting to the other" : " Joining");
		if (way == DOA2_WAY_LOBBY) strcpy(line[n++], " player");
		else
		{
			snprintf(line[n++], 32, "    %s", g_net_code);
			if (code[0])
			{
				line[n++][0] = 0;
				strcpy(line[n++], " If the host can't reach");
				strcpy(line[n++], " you, your code:");
				snprintf(line[n++], 32, "    %.20s", code);
			}
		}
	}
	if (!playing && (st & DOA2_NETF_OTHER))
	{
		line[n++][0] = 0;
		strcpy(line[n++], way == DOA2_WAY_HOST ? " A player here has another" : " A game here runs another");
		strcpy(line[n++], " version: both need the");
		strcpy(line[n++], " same release");
	}
	line[n++][0] = 0;
	if (playing)
	{
		page->pick |= 1u << n;
		g_net_row[n] = NROW_STATS;
		put_line(line[n++], "On screen:", kStats[g_joy->net_stats & 3]);
	}
	page->pick |= 1u << n;
	g_net_row[n] = NROW_LEAVE;
	strcpy(line[n++], playing ? " Leave the game" : " Cancel");
	return n;
}

int net_rows(char (*line)[32], int max, menu_page_t *page)
{
	int n = 0;
	memset(g_net_row, 0, sizeof(g_net_row));
	if (!g_joy || !g_joy->net_can)
	{
		g_net_editing = false;
		strcpy(line[n++], " Not ready yet");
		return n;
	}
	if (g_joy->net_state & 0xFF)
	{
		g_net_editing = false;
		return net_session_rows(line, page);
	}
	if (g_net_editing) return net_code_rows(line, page);
	auto pick = [&](int what) { g_net_row[n] = what; page->pick |= 1u << n; };
	uint32_t delay = g_joy->net_delay < kDelayChoices ? g_joy->net_delay : 0;
	pick(NROW_LOBBY);
	strcpy(line[n++], " Play online (the lobby)");
	pick(NROW_HOST);
	strcpy(line[n++], " Host a game");
	pick(NROW_LAN);
	strcpy(line[n++], " Join on this network");
	pick(NROW_CODE);
	strcpy(line[n++], " Join with a code");
	snprintf(line[n++], 32, "    %s", g_net_code);
	line[n++][0] = 0;
	pick(NROW_STATS);
	put_line(line[n++], "On screen:", kStats[g_joy->net_stats & 3]);
	pick(NROW_MODE);
	put_line(line[n++], "Mode:", g_joy->net_mode ? "Delay" : "Rollback");
	pick(NROW_DELAY);
	strcpy(line[n++], " Input delay:");
	snprintf(line[n++], 32, "    %s", kDelayNames[delay]);
	line[n++][0] = 0;
	if (g_joy->net_mode)
	{
		strcpy(line[n++], " Delay: both play the");
		strcpy(line[n++], " longer of the two delays.");
	}
	else if (delay == 0)
	{
		strcpy(line[n++], " Set from the ping before");
		strcpy(line[n++], " each round.");
	}
	else
	{
		if (delay == 1) strcpy(line[n++], " More delay, fewer");
		else if (delay == 2) strcpy(line[n++], " Less delay, more");
		else snprintf(line[n++], 32, " Always %u frames (%u ms):", (unsigned)delay - 3, ((unsigned)delay - 3) * 17);
		strcpy(line[n++], delay <= 2 ? " corrections, on your side." : " your side only.");
	}
	return n < max ? n : max;
}

int net_act(int row, int key)
{
	if (g_net_editing)
	{
		int at = g_net_cursor + g_net_cursor / 6;
		const char *c = strchr(kCodeChars, g_net_code[at]);
		int k = c ? (int)(c - kCodeChars) : 0, len = (int)strlen(kCodeChars);
		if (key == MENU_KEY_UP) g_net_code[at] = kCodeChars[(k + 1) % len];
		else if (key == MENU_KEY_DOWN) g_net_code[at] = kCodeChars[(k + len - 1) % len];
		else if (key == MENU_KEY_LEFT) g_net_cursor = (g_net_cursor + kCodeLength - 1) % kCodeLength;
		else if (key == MENU_KEY_RIGHT) g_net_cursor = (g_net_cursor + 1) % kCodeLength;
		else if (key == MENU_KEY_BACK) g_net_editing = false;
		else if (key == MENU_KEY_SELECT)
		{
			g_net_editing = false;
			code_save();
			if (g_joy) snprintf(g_joy->ask_code, sizeof(g_joy->ask_code), "%s", g_net_code);
			game_ask(DOA2_ASK_CODE);
			return MENU_EXTRA_CLOSE;
		}
		return MENU_EXTRA_DRAW;
	}
	int what = row >= 0 && row < 16 ? g_net_row[row] : NROW_NONE, way = key == MENU_KEY_LEFT ? -1 : 1;
	switch (what)
	{
	case NROW_STATS: game_ask(DOA2_ASK_STATS, way); break;
	case NROW_MODE:  game_ask(DOA2_ASK_MODE, way); break;
	case NROW_DELAY: game_ask(DOA2_ASK_DELAY, way); break;
	}
	if (key != MENU_KEY_SELECT) return MENU_EXTRA_STAY;
	// the rest is on the game's picture, so the OSD goes
	switch (what)
	{
	case NROW_LOBBY: game_ask(DOA2_ASK_LOBBY); return MENU_EXTRA_CLOSE;
	case NROW_HOST:  game_ask(DOA2_ASK_HOST); return MENU_EXTRA_CLOSE;
	case NROW_LAN:   game_ask(DOA2_ASK_LAN); return MENU_EXTRA_CLOSE;
	case NROW_LEAVE: game_ask(DOA2_ASK_LEAVE); return MENU_EXTRA_CLOSE;
	case NROW_CODE:
		g_net_editing = true;
		g_net_cursor = 0;
		return MENU_EXTRA_DRAW;
	}
	return MENU_EXTRA_STAY;
}

// the page drawn again when the game's state, the ping or a setting moves
int net_poll()
{
	static uint32_t shown;
	if (!g_joy) return MENU_EXTRA_STAY;
	uint32_t h = 0;
	for (uint32_t v : { g_joy->net_can, g_joy->net_state, g_joy->net_way, g_joy->net_ping, g_joy->net_mode, g_joy->net_delay,
		g_joy->net_stats }) h = h * 31 + v;
	for (const char *c = g_joy->net_code; *c; c++) h = h * 31 + (uint8_t)*c;
	if (h == shown) return MENU_EXTRA_STAY;
	shown = h;
	return MENU_EXTRA_DRAW;
}

int restart_act(int, int)
{
	pid_t child = (pid_t)g_child_pid;
	g_restart = true;
	if (child > 0) kill(child, SIGTERM);
	logf("restart asked");
	return MENU_EXTRA_CLOSE;
}

// Game settings, four pages of the OSD's: the arcade's own, as its test menu words them and saves them, and with them the
// volume (doa2.cfg's volume=), the stages' textures (stage_textures=), free play (freeplay=) and the blur (ko_blur=). The game does it,
// asked through the shared page. It takes what a fight needs as the fight is set up, and the sound's at once; two wait for
// a restart, with a "*". Off in online play, where both sides play the session's, and in the test menu
const char *const kLevels[] = { "Beginner", "Normal", "Hard", "Very hard" };
const char *const kLives[] = { "Smallest", "Small", "Normal", "Large", "Largest", "No limit" };
const char *const kTimes[] = { "30", "40", "50", "60", "No limit" };
const char *const kNations[] = { "Japan", "USA", "Export" };
const char *const kSpeakers[] = { "Stereo", "Mono" };
const char *const kTextures[] = { "Smaller", "All smaller", "Arcade" };
const char *const kOffOn[] = { "Off", "On" };
const char *const kBlurs[] = { "Arcade", "Clear" };

// by DOA2_SET_*. words, or a number shown with plus added, 0 as Off where off; step: a volume, not round
struct SetLine { const char *name; int min, max; const char *const *words; int plus; bool off; const char *unit; int step; };
const SetLine kSetLines[DOA2_SET_VALUES] = {
	{ " Difficulty", 0, 3, kLevels }, { " Life", 0, 4, nullptr, 1 },
	{ " Difficulty", 0, 3, kLevels }, { " Rounds", 0, 4, nullptr, 1 }, { " Life gauge", 0, 5, kLives }, { " Time", 0, 4, kTimes },
	{ " Difficulty", 0, 3, kLevels }, { " Rounds", 0, 4, nullptr, 1 }, { " Life gauge", 0, 5, kLives },
	{ " Difficulty", 0, 3, kLevels }, { " Life gauge", 0, 5, kLives }, { " Time", 0, 4, kTimes },
	{ " Rounds", 0, 4, nullptr, 1 }, { " Life gauge", 0, 5, kLives }, { " Time", 0, 4, kTimes },
	{ " Stage select", 0, 5, nullptr, 0, true, "after " }, { " Finish*", 0, 9, nullptr, 0, true, "wins: " },
	{ "Language", 0, 2, kNations }, { "Speaker", 0, 1, kSpeakers },
	{ "Music", -64, 63, nullptr, 0, false, "", 4 }, { "Effects", -64, 63, nullptr, 0, false, "", 4 },
	{ "Voices", -64, 63, nullptr, 0, false, "", 4 }, { "System voice", -64, 63, nullptr, 0, false, "", 4 },
	{ "Volume", 0, 100, nullptr, 0, true, "", 5 }, { "Textures*", 0, 2, kTextures }, { "Free play", 0, 1, kOffOn },
	{ "K.O. blur", 0, 1, kBlurs },
};

// each page's lines: DOA2_SET_*s, titles, gaps, and the line to the next page
enum { SET_GAP = -1, SET_NEXT = -3, SET_RESTART = -4, SET_TITLES = -10 };      // apart from MENU_ROW_BACK
const char *const kSetTitles[] = { " Story", " Time attack", " Tag battle", " Survival", " Versus" };
constexpr int kTitle(int i) { return SET_TITLES - i; }
const int kSetPages[][16] = {
	{ kTitle(0), DOA2_SET_STORY_LEVEL, DOA2_SET_STORY_LIFE, SET_GAP, kTitle(1), DOA2_SET_TIME_LEVEL, DOA2_SET_TIME_POINT,
		DOA2_SET_TIME_LIFE, DOA2_SET_TIME_TIME, SET_GAP, SET_NEXT },
	{ kTitle(2), DOA2_SET_TAG_LEVEL, DOA2_SET_TAG_POINT, DOA2_SET_TAG_LIFE, SET_GAP, kTitle(3), DOA2_SET_SURV_LEVEL,
		DOA2_SET_SURV_LIFE, DOA2_SET_SURV_TIME, SET_GAP, SET_NEXT },
	{ kTitle(4), DOA2_SET_VS_POINT, DOA2_SET_VS_LIFE, DOA2_SET_VS_TIME, DOA2_SET_VS_STAGE, DOA2_SET_VS_FINISH, SET_GAP,
		DOA2_SET_NATION, SET_GAP, SET_NEXT },
	{ DOA2_SET_VOLUME, DOA2_SET_SPEAKER, DOA2_SET_BGM, DOA2_SET_SE, DOA2_SET_VOICE, DOA2_SET_SYS, DOA2_SET_TEXTURES,
		DOA2_SET_BLUR, DOA2_SET_FREEPLAY, SET_GAP, DOA2_SET_TEST, DOA2_SET_DEFAULTS, SET_RESTART, SET_NEXT },
};
const int kSetCounts[] = { 11, 11, 10, 14 };
constexpr int SET_PAGES = 4;
const char *const kSetNext[SET_PAGES] = { "Tag battle, survival", "Versus, language", "Sound, test menu", "Story, time attack" };

uint32_t g_set_serial;
int g_set_pending = -1, g_set_pending_value;
int g_set_page;
int g_set_cursor = -1;            // after a page turn: SET_NEXT's line, or MENU_ROW_BACK
int g_set_row[16];                // what each line of the page is: a DOA2_SET_* or SET_*

// what stands, or what was just asked for
int set_value(int which)
{
	if (which == g_set_pending && (g_joy->set_taken >> 16) != g_set_serial) return g_set_pending_value;
	return g_joy->set_value[which];
}

void set_ask(int which, int value)
{
	g_set_serial = (g_set_serial + 1) & 0xFFFF;
	g_set_pending = which < DOA2_SET_VALUES ? which : -1, g_set_pending_value = value;
	__sync_synchronize();
	g_joy->set_asked = g_set_serial << 16 | (uint32_t)which << 8 | (uint8_t)value;
	logf("settings: %d asked for as %d", which, value);
}

void set_line(char *line, int which, uint32_t st)
{
	const SetLine &s = kSetLines[which];
	char w[32];
	int v = set_value(which);
	if (v < s.min || v > s.max) strcpy(w, "?");
	else if (s.words) snprintf(w, sizeof(w), "%s", s.words[v]);
	else if (s.off && v == 0) strcpy(w, "Off");
	else snprintf(w, sizeof(w), "%s%d", s.unit ? s.unit : "", v + s.plus);
	if ((which == DOA2_SET_VS_FINISH && (st & DOA2_SETS_NEW_FINISH)) || (which == DOA2_SET_TEXTURES && (st & DOA2_SETS_NEW_TEXTURES)))
		strcat(w, " (new)");
	put_line(line, s.name, w);
}

int set_rows(char (*line)[32], int max, menu_page_t *page)
{
	uint32_t st = g_joy ? g_joy->set_state : 0;
	bool off = st & (DOA2_SETS_ONLINE | DOA2_SETS_TEST);
	int n = 0, next = -1;
	for (int i = 0; i < 16; i++) g_set_row[i] = SET_GAP;
	if (!(st & DOA2_SETS_READY))
	{
		strcpy(line[n++], " Not ready yet");
		return n;
	}
	bool star = false;
	for (int i = 0; i < kSetCounts[g_set_page] && n < max - 1; i++)
	{
		int which = kSetPages[g_set_page][i];
		if (which <= SET_TITLES) strcpy(line[n++], kSetTitles[SET_TITLES - which]);
		else if (which == SET_GAP) line[n++][0] = 0;
		else
		{
			bool can = !off || which == DOA2_SET_VOLUME || which == SET_NEXT || which == SET_RESTART;
			if (which >= DOA2_SET_TAG_LEVEL && which <= DOA2_SET_TAG_LIFE && (st & DOA2_SETS_NO_TAG)) can = false;
			if (which >= DOA2_SET_SURV_LEVEL && which <= DOA2_SET_SURV_TIME && (st & DOA2_SETS_NO_SURV)) can = false;
			if (which == DOA2_SET_TEST) strcpy(line[n], " Test menu");
			else if (which == DOA2_SET_DEFAULTS) strcpy(line[n], " Default settings");
			else if (which == SET_RESTART)
				strcpy(line[n], st & (DOA2_SETS_NEW_FINISH | DOA2_SETS_NEW_TEXTURES) ? " Restart to take the changes" : " Restart the game");
			else if (which == SET_NEXT) put_line(line[n], kSetNext[g_set_page], "\x16"), next = n;
			else set_line(line[n], which, st);
			star |= which == DOA2_SET_VS_FINISH || which == DOA2_SET_TEXTURES;
			if (can) page->pick |= 1u << n;
			else page->dim |= 1u << n;
			g_set_row[n++] = which;
		}
	}
	char no[8];
	snprintf(no, sizeof(no), "%d/%d", g_set_page + 1, SET_PAGES);
	put_line(line[n++], st & DOA2_SETS_ONLINE ? "Off in online play" : st & DOA2_SETS_TEST ? "Off in the test menu" :
		star ? "* needs a restart" : "", no);
	page->arrows = OSD_ARROW_LEFT | OSD_ARROW_RIGHT;
	if (g_set_cursor == SET_NEXT) page->cursor = next;
	else if (g_set_cursor == MENU_ROW_BACK) page->cursor = n;
	g_set_cursor = -1;
	return n;
}

int set_act(int row, int key)
{
	int which = row == MENU_ROW_BACK ? MENU_ROW_BACK : row >= 0 && row < 16 ? g_set_row[row] : SET_GAP;
	if (!g_joy) return MENU_EXTRA_STAY;
	// left or right where there's no value, or the line to the next page chosen
	if (which == SET_NEXT || (key != MENU_KEY_SELECT && (which == MENU_ROW_BACK || which == DOA2_SET_TEST ||
		which == DOA2_SET_DEFAULTS || which == SET_RESTART)))
	{
		g_set_page = (g_set_page + (key == MENU_KEY_LEFT ? SET_PAGES - 1 : 1)) % SET_PAGES;
		g_set_cursor = which == MENU_ROW_BACK ? MENU_ROW_BACK : SET_NEXT;
		return MENU_EXTRA_DRAW;
	}
	if (which >= 0 && which < DOA2_SET_VALUES)
	{
		const SetLine &s = kSetLines[which];
		int v = set_value(which), way = key == MENU_KEY_LEFT ? -1 : 1, count = s.max - s.min + 1;
		if (s.step)
		{
			// whole steps, not round: the loudest never comes after none
			int on = (v + 128) / s.step * s.step - 128 / s.step * s.step;
			v = way < 0 && on != v ? on : on + way * s.step;
			v = v < s.min ? s.min : v > s.max ? s.max : v;
		}
		else v = s.min + (v - s.min + way + count) % count;
		set_ask(which, v);
	}
	else if (which == DOA2_SET_DEFAULTS) set_ask(DOA2_SET_DEFAULTS, 0);
	else if (which == DOA2_SET_TEST)
	{
		set_ask(DOA2_SET_TEST, 0);
		return MENU_EXTRA_CLOSE;
	}
	else if (which == SET_RESTART) return restart_act(-1, key);
	return MENU_EXTRA_DRAW;
}

// the page drawn again when the game's settings or their state move
int set_poll()
{
	static uint32_t shown;
	if (!g_joy) return MENU_EXTRA_STAY;
	uint32_t h = g_joy->set_state * 31 + g_joy->set_taken;
	for (int i = 0; i < DOA2_SET_VALUES; i++) h = h * 31 + (uint8_t)g_joy->set_value[i];
	if (h == shown) return MENU_EXTRA_STAY;
	shown = h;
	return MENU_EXTRA_DRAW;
}

// the game asks for the graphics core's reset (doa2_joy_shm.h): the core's reset line alone, by Main's own hand, as
// nothing else may write to that register beside it
uint32_t g_reset_seen;

void core_reset_poll()
{
	if (!g_joy || g_joy->reset_asked == g_reset_seen) return;
	g_reset_seen = g_joy->reset_asked;
	fpga_core_reset(1);
	usleep(1000);
	__sync_synchronize();
	g_joy->reset_held = g_reset_seen;
	uint64_t from = now_ms();
	while (*(volatile uint32_t *)&g_joy->reset_go != g_reset_seen && now_ms() - from < 300) usleep(200);
	fpga_core_release();
	logf("the graphics core reset for the game, %u ms", (unsigned)(now_ms() - from));
}

pid_t game_start()
{
	if (g_joy)
	{
		g_joy->reset_can = 1;
		g_reset_seen = g_joy->reset_asked;
	}
	if (g_joy) g_joy->pause_state = DOA2_PAUSE_RUNNING, g_joy->net_can = 0, g_joy->net_state = DOA2_NET_OFF, g_joy->set_state = 0;
	g_load = {};
	int log;
	if (logs_off()) log = open("/dev/null", O_WRONLY | O_CLOEXEC);
	else
	{
		mkdir(kLogDir, 0755);	// turned on since the core started
		rename(kRunLog, kPrevLog);
		log = open(kRunLog, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
	}
	pid_t pid = fork();
	if (pid == 0)
	{
		prctl(PR_SET_PDEATHSIG, SIGTERM);
		cpu_set_t all;
		CPU_ZERO(&all);
		CPU_SET(0, &all);
		CPU_SET(1, &all);
		sched_setaffinity(0, sizeof(all), &all);
		signal(SIGINT, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGHUP, SIG_DFL);

		int null = open("/dev/null", O_RDONLY);
		if (null >= 0) dup2(null, 0);
		if (log >= 0)
		{
			dup2(log, 1);
			dup2(log, 2);
		}
		if (chdir(kHome)) _exit(126);
		setenv("DOA2_JOY_SHM", DOA2_JOY_SHM_PATH, 1);
		// a test binary can stand in for the game until the next boot
		char alt[256] = {};
		FILE *f = fopen(kTestRun, "r");
		if (f)
		{
			if (fgets(alt, sizeof(alt), f)) alt[strcspn(alt, "\r\n")] = 0;
			fclose(f);
		}
		const char *exe = alt[0] ? alt : kGame;
		const char *argv[2] = { exe, nullptr };
		execv(exe, (char *const *)argv);
		_exit(127);
	}
	if (log >= 0) close(log);
	return pid;
}

// the pads read about twice a frame (the game reads them once a frame); more often only costs the game's CPU
const useconds_t kPollUs = 8000;

// The game's drawing (SCHED_FIFO 4) and sound (5) have threads on this processor, which would keep the pads waiting for a
// whole frame's drawing: the loop goes before them, for a few microseconds at a time. While the OSD is open it is an
// ordinary task again, as the menu may read files. The game's process doesn't inherit it
void pads_first(bool on)
{
	static bool was;
	if (on == was) return;
	struct sched_param sp = {};
	sp.sched_priority = on ? 6 : 0;
	if (sched_setscheduler(0, (on ? SCHED_FIFO : SCHED_OTHER) | SCHED_RESET_ON_FORK, &sp))
	{
		static bool told;
		if (!told) logf("the pads' priority: %s", strerror(errno));
		told = true;
		return;
	}
	was = on;
}

uint64_t now_us()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

// runs the OSD and the pads until the game exits; returns its wait status
int game_wait(pid_t pid)
{
	int status = 0;
	uint64_t began = now_us(), turns = 0, sum = 0, most = 0, most_at = 0, over = 0;	// a turn's time without the OSD, for the log
	for (;;)
	{
		pid_t rc = waitpid(pid, &status, WNOHANG);
		if (rc == pid || (rc < 0 && errno != EINTR))
		{
			pads_first(false);
			if (turns)
				logf("the pads' loop: %u us a turn, %u over 2 ms, %u us at most, %u ms in", (unsigned)(sum / turns), (unsigned)over,
					(unsigned)most, (unsigned)(most_at / 1000));
			return rc == pid ? status : -1;
		}
		bool first = !user_io_osd_is_visible();
		pads_first(first);
		uint64_t from = now_us();

		if (is_fpga_ready(1))
		{
			video_poll();
			frame_timer();
			input_poll(0);
			if (g_joy)
			{
				uint32_t mask[DOA2_JOY_PLAYERS];
				input_get_joy_mask(mask, DOA2_JOY_PLAYERS);
				for (int i = 0; i < DOA2_JOY_PLAYERS; i++) g_joy->joy_mask[i] = pinedra_to_doa2(mask[i]);
			}
		}
		core_reset_poll();
		load_show(pid);
		pause_label();
		if (g_said && menu_present() == 0)
		{
			InfoMessage(g_said, 2500, "Pause");
			g_said = nullptr;
		}
		HandleUI();
		OsdUpdate();
		if (first)
		{
			uint64_t took = now_us() - from;
			turns++;
			sum += took;
			over += took > 2000;
			if (took > most) most = took, most_at = from - began;
		}
		usleep(kPollUs);
	}
}

}  // namespace

// Called on game exit and before Main replaces this process on a core change.
void doa2_release_console()
{
	pads_first(false);	// the program that comes after keeps the priority otherwise
	if (g_vt_fd < 0) return;
	if (ioctl(g_vt_fd, KDSETMODE, KD_TEXT))
		logf("KD_TEXT failed: %s", strerror(errno));
	close(g_vt_fd);
	g_vt_fd = -1;
}

int main(int argc, char *argv[])
{
	cpu_set_t set;
	CPU_ZERO(&set);
	CPU_SET(1, &set);
	sched_setaffinity(0, sizeof(set), &set);

	offload_start();
	fpga_io_init();

	if (!logs_off())
	{
		mkdir(kLogDir, 0755);
		g_log = fopen(kLog, "we");
	}
	logf("MiSTer_DOA2 %s, core %s, %s", version + 5, argc > 1 ? argv[1] : "?", argc > 2 ? argv[2] : "no mgl");

	if (!is_fpga_ready(1))
	{
		logf("FPGA not ready");
		return 1;
	}

	FindStorage();
	user_io_init(argc > 1 ? argv[1] : "", argc > 2 ? argv[2] : nullptr);
	if (strcasecmp(user_io_get_core_name(), kCoreName))
	{
		logf("core is %s, not %s", user_io_get_core_name(), kCoreName);
		back_to_menu();
	}
	mgl_get()->done = 1;

	struct sigaction sa = {};
	sa.sa_handler = on_signal;
	sigaction(SIGINT, &sa, nullptr);
	sigaction(SIGTERM, &sa, nullptr);
	sigaction(SIGHUP, &sa, nullptr);

	if (!FileExists(kTestRun, 0) && !FileExists(kGame, 0)) fail(" Missing games/doa2/\n doa2-pinedra");
	joy_open();
	code_load();
	set_ovr_buttons(g_buttons, 0);
	set_ovr_buttons(g_defaults, 1);
	set_ovr_buttons(g_defaults, 2);
	parse_buttons();  // the names in the autofire message too
	input_set_map_name(kMapName);
	pinedra_settings();
	test_clock();
	menu_core_entry = 1;  // the OSD's way out: Pinedra's core has no Exit
	menu_extra[0].label = g_pause_label;
	menu_extra[0].act = pause_act;
	menu_extra[1].label = " Netplay                   \x16";
	menu_extra[1].title = "Netplay";
	menu_extra[1].rows = net_rows;
	menu_extra[1].act = net_act;
	menu_extra[1].poll = net_poll;
	menu_extra[2].label = " Game settings             \x16";
	menu_extra[2].title = "Game settings";
	menu_extra[2].rows = set_rows;
	menu_extra[2].act = set_act;
	menu_extra[2].poll = set_poll;
	menu_extra[3].label = " Restart the game";
	menu_extra[3].act = restart_act;
	menu_extra[3].gap = 1;
	acquire_console();
	input_set_joy_passthrough(1);

	// the OSD and pad loop stays on CPU 1, set above: the game's thread runs SCHED_FIFO on CPU 0
	for (;;)
	{
		g_restart = false;
		pid_t pid = game_start();
		if (pid < 0) fail(" Cannot start the game");
		g_child_pid = pid;
		logf("game pid %d", pid);

		int status = game_wait(pid);
		g_child_pid = -1;

		if (WIFEXITED(status)) logf("game exit %d", WEXITSTATUS(status));
		else if (WIFSIGNALED(status)) logf("game signal %d", WTERMSIG(status));

		if (g_signal)
		{
			logf("wrapper signal %d", (int)g_signal);
			back_to_menu();
		}
		// main_mister.c's EXIT_ (logs/last-run.log has the whole of it)
		switch (WIFEXITED(status) ? WEXITSTATUS(status) : 0)
		{
		case 6: fail(" The graphics core stopped,\n and the game had to end.\n You can start it again.", 8);
		case 127: fail(" Cannot start the game");
		case 11: fail(" No game data found. Put\n MAME's doa2m.zip (or .7z)\n in games/doa2/roms", 10);
		case 12: fail(" The Pinedra GPU did not\n start: see games/doa2/\n logs/last-run.log", 10);
		case 13: fail(" The game stopped: see\n games/doa2/logs/\n last-run.log", 10);
		}
		if (!g_restart) back_to_menu();
	}
}
