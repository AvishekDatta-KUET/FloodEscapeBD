#include "simulation.h"
#include "report.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
#else
#include <sys/select.h>
#include <unistd.h>
#endif

static bool g_ansi = true;
static const double kSpeeds[6] = {0.5, 1.0, 1.5, 2.0, 3.0, 4.0};
static const char* SCORE_FILE = "floodescape_scores.txt";

static void consoleInit()
{
#ifdef _WIN32
    system("mode con: cols=134 lines=54");
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    g_ansi = false;
    if (GetConsoleMode(h, &mode) && SetConsoleMode(h, mode | 0x0004)) g_ansi = true;   // VT colours
#else
    std::cout << "\x1b[8;54;134t" << std::flush;
#endif
}
static void clearScreen()
{
    if (g_ansi) std::cout << "\x1b[2J\x1b[H" << std::flush;
#ifdef _WIN32
    else system("cls");
#endif
}
static bool keyPressed()
{
#ifdef _WIN32
    if (_kbhit())
    {
        while (_kbhit()) _getch();
        return true;
    }
    return false;
#else
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    if (select(1, &fds, nullptr, nullptr, &tv) > 0)
    {
        char b[256];
        if (read(0, b, sizeof b) < 0) {} return true;
    }
    return false;
#endif
}
static void sleepMs(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

static std::string paint(int bg, int fg, const std::string& t)
{
    if (!g_ansi) return t;
    return "\x1b[48;5;" + std::to_string(bg) + ";38;5;" + std::to_string(fg) + "m" + t + "\x1b[0m";
}
static std::string fgc(int fg, const std::string& t)
{
    if (!g_ansi) return t;
    return "\x1b[38;5;" + std::to_string(fg) + "m" + t + "\x1b[0m";
}
static std::string head(const std::string& t)
{
    if (!g_ansi) return "== " + t + " ==";
    std::string txt = " " + t + " ";
    if ((int)txt.size() < 64) txt += std::string(64 - txt.size(), ' ');
    return "\x1b[1;48;5;24;38;5;159m" + txt + "\x1b[0m";
}
static int visLen(const std::string& s)
{
    int n = 0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '\x1b')
        {
            while (i < s.size() && s[i] != 'm') ++i;
        }
        else ++n;
    }
    return n;
}
static std::string padTo(const std::string& s, int w)
{
    int v = visLen(s);
    return v >= w ? s : s + std::string(w - v, ' ');
}
static std::string clip(const std::string& s, int w)
{
    return (int)s.size() <= w ? s : s.substr(0, w - 1) + "~";
}
static std::string f1(double v, int p = 1)
{
    char b[32];
    snprintf(b, sizeof b, "%.*f", p, v);
    return b;
}
static int riskBg(RiskLevel l)
{
    return l == RiskLevel::Safe ? 34 : l == RiskLevel::Warning ? 220 : l == RiskLevel::Danger ? 208 : 196;
}
static int riskFg(RiskLevel l)
{
    return l == RiskLevel::Safe ? 118 : l == RiskLevel::Warning ? 226 : l == RiskLevel::Danger ? 214 : 203;
}
static const char* riskName(RiskLevel l)
{
    return l == RiskLevel::Safe ? "SAFE" : l == RiskLevel::Warning ? "WARN" : l == RiskLevel::Danger ? "DANGER" : "CRIT";
}
static std::string boxLine(const std::string& t)
{
    std::string s = "| " + t;
    if ((int)s.size() < 71) s += std::string(71 - s.size(), ' ');
    return s + "|";
}


struct ScoreEntry
{
    int scen = 0, score = 0, ticks = 0;
    std::string name;
};
struct BetterScore
{
    bool operator()(const ScoreEntry& a, const ScoreEntry& b) const
    {
        return a.score > b.score;
    }
};


class UI
{
    Simulation& sim;
    std::string message, player = "Commander";
    std::vector<std::string> vizLines, cardPlain;
    int cardColor = 46;
    int overlayMode = 0;
    int viewMode = 0;
    std::vector<int> visitIndex, vizPath;
    int shown = 0, floodSpeedIdx = 1;
    bool running = false, cardShown = false;
    Heap<ScoreEntry, BetterScore> board;
    ReportExporter exporter;


    void loadScores()
    {
        std::ifstream f(SCORE_FILE);
        ScoreEntry e;
        while (f >> e.scen >> e.score >> e.ticks >> e.name) board.push(e);
    }
    void saveScore(const ScoreEntry& e)
    {
        std::ofstream f(SCORE_FILE, std::ios::app);
        f << e.scen << ' ' << e.score << ' ' << e.ticks << ' ' << e.name << "\n";
    }
    std::vector<ScoreEntry> top(int scen, int n) const
    {
        Heap<ScoreEntry, BetterScore> c = board;
        std::vector<ScoreEntry> out;
        while (!c.empty() && (int)out.size() < n)
        {
            ScoreEntry e = c.pop();
            if (e.scen == scen) out.push_back(e);
        }
        return out;
    }
    std::vector<LbRow> allScores() const
    {
        Heap<ScoreEntry, BetterScore> c = board;
        std::vector<LbRow> out;
        while (!c.empty())
        {
            ScoreEntry e = c.pop();
            LbRow r;
            r.scen = e.scen;
            r.score = e.score;
            r.ticks = e.ticks;
            r.name = e.name;
            out.push_back(r);
        }
        return out;
    }
    int bestScore(int scen) const
    {
        std::vector<ScoreEntry> t = top(scen, 1);
        return t.empty() ? 0 : t[0].score;
    }

    // drawing
    std::string symOf(const Node& n) const;
    std::string heatCell(int id) const;
    std::string cellText(int id) const;
    void buildMapLines(std::vector<std::string>& L) const;
    void buildEventLines(std::vector<std::string>& L) const;
    void buildStatsLines(std::vector<std::string>& R) const;
    void buildPriorityLines(std::vector<std::string>& R) const;
    void buildRouteLines(std::vector<std::string>& R) const;
    void buildShelterLines(std::vector<std::string>& R) const;
    void buildAdvisorLines(std::vector<std::string>& L) const;
    void buildAlgoLines(std::vector<std::string>& R) const;
    void render();

    // actions
    void autoplay();
    void animate(const RouteResult& r, const std::string& title);
    void runViz(const std::string& what);
    void showOps();
    void setSpeed(int delta);
    void help();
    void showCard();
    void exportNow(bool openBrowser, const std::string& htmlName = "");
    void goHome();
    void drawCardLines();
    bool title(bool missionRunning);
    void freshMission();
    void handle(const std::string& line, bool& quit);
public:
    explicit UI(Simulation& s) : sim(s) {}
    void run();
};

// map
std::string UI::symOf(const Node& n) const
{
    switch (n.type)
    {
    case CellType::River:
        return "~~";
    case CellType::Empty:
        return "  ";
    case CellType::Road:
        return "==";
    case CellType::House:
        return "h ";
    case CellType::School:
        return "S ";
    case CellType::Hospital:
        return "+ ";
    default:
        return "A ";
    }
}


std::string UI::heatCell(int id) const
{
    std::string s = symOf(sim.graph.nodes[id]);
    if (viewMode == 1)
    {
        static const int ramp[10] = {236, 17, 18, 19, 20, 26, 32, 38, 45, 51};
        double d = sim.depth[id];
        int k = d < 0.05 ? 0 : std::min(9, 1 + (int)(d / 0.25));
        return paint(ramp[k], k > 6 ? 16 : 252, s);
    }
    int p = sim.pop.total(id);
    if (p <= 0) return paint(236, 240, s);
    if (viewMode == 2)
    {
        static const int ramp[6] = {28, 34, 148, 214, 202, 196};
        int k = p <= 4 ? 0 : p <= 8 ? 1 : p <= 15 ? 2 : p <= 30 ? 3 : p <= 50 ? 4 : 5;
        return paint(ramp[k], 16, s);
    }
    double sl = sim.slack[id];
    return paint(sl < 0 ? 196 : sl < 4 ? 208 : sl < 8 ? 220 : 34, 16, s);
}

std::string UI::cellText(int id) const
{
    const Node& n = sim.graph.nodes[id];
    double d = sim.depth[id];
    RiskLevel rl = sim.riskLevel[id];

    for (int i = 0; i < sim.rescue.ring.size(); ++i)
        if (sim.rescue.ring.at(i).cellAt(sim.tick) == id) return paint(51, 16, "B" + std::to_string(sim.rescue.ring.at(i).id % 10));

    if (overlayMode == 1 && !visitIndex.empty())
    {
        for (size_t k = 0; k < vizPath.size(); ++k) if (vizPath[k] == id && shown >= (int)visitIndex.size()) return paint(201, 231, "**");
        int k = visitIndex[id];
        if (k >= 0 && k < shown)
        {
            char b[8];
            snprintf(b, sizeof b, "%2d", k % 100);
            return paint(k == shown - 1 ? 51 : 30, 231, b);
        }
    }
    if (overlayMode == 2 && sim.comp[id] >= 0)
    {
        int c = sim.comp[id];
        static const int pal[6] = {25, 90, 94, 61, 30, 130};
        std::string s(1, (char)('A' + c % 26));
        s += " ";
        return paint(!sim.regionHasGoal[c] ? 124 : pal[c % 6], 231, s);
    }
    if (viewMode != 0 && isLand(n.type)) return heatCell(id);
    if (viewMode == 1) return heatCell(id);

    bool onRoute = false;
    for (SinglyLinkedList<int>::Node* p = sim.currentRoute.head(); p; p = p->next) if (p->val == id)
        {
            onRoute = true;
            break;
        }

    switch (n.type)
    {
    case CellType::River:
        return paint(27, 117, "~~");
    case CellType::Empty:
        return d >= 0.25 ? paint(31, 117, "~ ") : paint(236, 239, ". ");
    case CellType::Road:
        if (!sim.pass[id]) return sim.tick < sim.evUntil[id] ? paint(244, 196, "XX") : paint(244, 33, "~~");   // gray = blocked
        if (onRoute) return paint(201, 231, "**");
        if (sim.sandbag[id]) return paint(94, 231, "sb");
        if (d >= 0.25) return paint(27, riskFg(rl), "~=");
        return paint(riskBg(rl), 16, "==");
    default:
        break;
    }
    char sym = n.type == CellType::House ? 'h' : n.type == CellType::School ? 'S' : n.type == CellType::Hospital ? '+' : 'A';
    int people = sim.pop.total(id);
    if (n.type == CellType::Shelter)
    {
        int si = sim.shelters.indexOfNode[id];
        const ShelterInfo& s = sim.shelters.list[si];
        if (s.floodClosed) return paint(244, 196, "Ax");
        if (sim.tick < s.closedUntil) return paint(244, 196, "A!");
        if (sim.tick < s.fullUntil || sim.shelters.freeCapacity(si, sim.tick) == 0) return paint(135, 231, "AF");
        return paint(28, 231, std::string("A") + (char)('0' + std::min(9, s.occupancy * 10 / std::max(1, s.capacity))));
    }
    char second = people <= 0 ? ' ' : people <= 8 ? '.' : people <= 25 ? 'o' : 'O';
    if (sim.isPinned(id)) second = '*';
    std::string txt = std::string(1, sym) + second;
    if (onRoute) return paint(201, 231, txt);
    if (d >= 0.25) return paint(27, riskFg(rl), txt);
    return paint(riskBg(rl), 16, txt);
}

void UI::buildMapLines(std::vector<std::string>& L) const
{
    static const char* names[4] = {"normal", "WATER DEPTH ", "POPULATION ", "URGENCY "};
    L.push_back(head(std::string("FLOOD MAP - ") + names[viewMode]));
    for (int y = 0; y < sim.graph.H; ++y)
    {
        std::string row = " ";
        for (int x = 0; x < sim.graph.W; ++x) row += cellText(y * sim.graph.W + x);
        L.push_back(row);
    }
    if (viewMode == 3)
        L.push_back(" " + paint(34, 16, "  ") + "8+ ticks spare " + paint(220, 16, "  ") + "4-8 " + paint(208, 16, "  ") + "0-4 " + paint(196, 16, "  ") + "CUT OFF");
    else if (viewMode == 1)
        L.push_back(" " + paint(17, 252, "  ") + "shallow " + paint(26, 252, "  ") + "0.5m " + paint(38, 16, "  ") + "1.2m " + paint(51, 16, "  ") + "2m+ deep");
    else if (viewMode == 2)
        L.push_back(" " + paint(28, 16, "  ") + "1-4 people " + paint(148, 16, "  ") + "9-15 " + paint(214, 16, "  ") + "16-30 " + paint(196, 16, "  ") + "50+");
    else
        L.push_back(" " + paint(27, 117, "~~") + "water" + paint(34, 16, "  ") + "safe" + paint(220, 16, "  ") + "warn" + paint(208, 16, "  ") + "danger" +
                    paint(196, 16, "  ") + "crit" + paint(244, 196, "XX") + "blocked" + paint(201, 231, "**") + "route" + paint(51, 16, "B1") + "boat" +
                    paint(94, 231, "sb") + "sandbag" + paint(135, 231, "AF") + "full");
}

void UI::buildEventLines(std::vector<std::string>& L) const
{
    L.push_back(head("EVENT LOG"));
    int n = sim.elog.size(), shownN = std::min(n, 7);
    for (int i = n - shownN; i < n; ++i) L.push_back(" " + clip(sim.elog.line(i), 66));
    for (int i = shownN; i < 7; ++i) L.push_back("");
}

// -------- right panels ----
void UI::buildStatsLines(std::vector<std::string>& R) const
{
    const Stats& s = sim.stats.cur;

    R.push_back(head("CURRENT SITUATION"));

    // Population status
    R.push_back(
        " Total population      : " +
        std::to_string(s.initial)
    );

    R.push_back(
        " Still on land         : " +
        fgc(226, std::to_string(s.remaining))
    );

    R.push_back(
        " Evacuated safely      : " +
        fgc(46, std::to_string(s.evacuated))
    );

    R.push_back(
        " In transit            : " +
        std::to_string(s.inTransit)
    );

    R.push_back(
        " In shelters           : " +
        std::to_string(s.inShelters)
    );

    R.push_back("");
    R.push_back(head("EMERGENCY STATUS"));

    R.push_back(
        " People needing help   : " +
        fgc(s.trapped ? 196 : 46, std::to_string(s.trapped))
    );

    R.push_back(
        " Isolated groups       : " +
        std::to_string(s.isolatedGroups)
    );

    R.push_back(
        " Connected regions     : " +
        std::to_string(s.regions)
    );

    R.push_back("");
    R.push_back(head("FLOOD & ROAD CONDITIONS"));

    R.push_back(
        " Water level           : " +
        fgc(39, f1(s.level, 2) + " m")
    );

    R.push_back(
        " Blocked roads         : " +
        std::to_string(s.blockedRoads)
    );

    R.push_back(
        " Rainfall              : " +
        (sim.flood.rainTicks > 0
         ? fgc(39, "Ongoing")
         : std::string("Stopped"))
    );

    R.push_back("");
    R.push_back(head("RESCUE RESOURCES"));

    R.push_back(
        " Shelters available    : " +
        std::to_string(s.activeShelters) +
        "/" +
        std::to_string(s.totalShelters)
    );

    R.push_back(
        " Rescue boats in use   : " +
        std::to_string(s.boatsBusy) +
        "/" +
        std::to_string(s.boatsTotal)
    );

    R.push_back(
        " Sandbags remaining    : " +
        std::to_string(sim.sandbagsLeft)
    );


    R.push_back("");
    R.push_back(head("RECENT EVACUATION ACTIVITY"));

    R.push_back(
        " Recent arrivals       : [" +
        sim.stats.sparkline(30) +
        "]"
    );
}

void UI::buildPriorityLines(std::vector<std::string>& R) const
{
    R.push_back(head("EVACUATION PRIORITY"));

    for (int i = 0; i < 6; ++i)
    {
        if (i >= sim.topList.size())
        {
            R.push_back("");
            continue;
        }

        const RiskEntry& e = sim.topList[i];
        RiskLevel l = sim.riskLevel[e.node];
        double sl = sim.slack[e.node];


        std::string status;

        if (sl < -50)
            status = fgc(196, "CUT OFF");
        else if (sl < 0)
            status = fgc(196, "OVERDUE");
        else if (sl < 8)
            status = fgc(214, std::to_string((int)sl) + " min left");
        else
            status = fgc(46, "ON TIME");

        std::string marker = sim.isPinned(e.node) ? "* " : "  ";

        R.push_back(
            " " +
            std::to_string(i + 1) +
            ". " +
            marker +
            padTo(fgc(riskFg(l), riskName(l)), 6) +
            "  " +
            sim.label(e.node) +
            "  | Risk: " +
            f1(e.risk, 1) +
            " | People: " +
            std::to_string(e.pop) +
            " | " +
            status
        );
    }

    R.push_back("");
    R.push_back(" * = priority location");
}

void UI::buildRouteLines(std::vector<std::string>& R) const
{
    R.push_back(head("CURRENT EVACUATION ROUTE"));
    if (sim.routeInfo.empty())
    {
        R.push_back(" (no evacuation this tick)");
        R.push_back("");
        R.push_back("");
        return;
    }
    size_t pos = sim.routeInfo.find("  hops");
    R.push_back(" " + (pos == std::string::npos ? sim.routeInfo : sim.routeInfo.substr(0, pos)));
    R.push_back(" " + (pos == std::string::npos ? std::string() : sim.routeInfo.substr(pos + 2)));
    std::string p = " ";
    int k = 0;
    for (SinglyLinkedList<int>::Node* n = sim.currentRoute.head(); n; n = n->next, ++k)
    {
        if (k >= 8)
        {
            p += "...";
            break;
        }
        p += sim.label(n->val) + (n->next ? ">" : "");
    }
    R.push_back(p);
}

void UI::buildShelterLines(std::vector<std::string>& R) const
{
    R.push_back(head("SHELTERS"));
    std::vector<int> ids;
    sim.shelters.freeBST.inorder([&](long long, int si)
    {
        ids.push_back(si);
    });
    for (size_t k = 0; k < ids.size(); ++k)
    {
        int si = ids[k];
        const ShelterInfo& s = sim.shelters.list[si];
        std::string st = s.floodClosed ? fgc(196, "FLOODED") : sim.tick < s.closedUntil ? fgc(196, "CLOSED") :
                         (sim.tick < s.fullUntil || sim.shelters.freeCapacity(si, sim.tick) == 0) ? fgc(135, "FULL") : fgc(46, "OPEN");
        R.push_back(" " + padTo(sim.label(s.node), 6) + " " + padTo(std::to_string(s.occupancy) + "(+" + std::to_string(s.reserved) + ")/" + std::to_string(s.capacity), 13) +
                    " free " + padTo(std::to_string(sim.shelters.freeCapacity(si, sim.tick)), 4) + st);
    }
}

void UI::buildAdvisorLines(std::vector<std::string>& L) const
{
    L.push_back(head("Recommendations"));
    std::vector<std::string> a = sim.advice();
    for (size_t i = 0; i < a.size() && i < 6; ++i)
    {
        char c = a[i][0];
        int col = c == '!' ? 196 : c == '*' ? 226 : c == '+' ? 46 : 51;
        L.push_back(" " + fgc(col, clip(a[i], 66)));
    }
}

void UI::buildAlgoLines(std::vector<std::string>& R) const
{
    R.push_back(head("SITUATION OVERVIEW"));

    // Evacuation status
    R.push_back(
        " Waiting for evacuation : " +
        std::to_string(sim.lastQueued) + " groups"
    );

    R.push_back(
        " Sent to safety         : " +
        std::to_string(sim.lastProcessed) + " groups"
    );

    R.push_back(
        " Rescue support         : " +
        (sim.lastSortName.empty() ? "Ready" : sim.lastSortName)
    );


    R.push_back(
        " Safe route checks      : " +
        std::to_string(sim.lastSettled) + " locations"
    );

    R.push_back(
        " Connected areas        : " +
        std::to_string(sim.regionCount)
    );

    R.push_back(
        " Isolated groups        : " +
        (sim.isolatedGroups == 0
         ? "None"
         : std::to_string(sim.isolatedGroups))
    );

    // Risk information
    R.push_back("");
    R.push_back(head("RISK ASSESSMENT"));

    R.push_back(
        " Risk factors           : Water, population,"
        " vulnerability and distance"
    );

    R.push_back(
        " Risk calculation       : " +
        clip(sim.risk.infix(), 52)
    );

    R.push_back("");
    R.push_back(head("EVACUATION PLAN"));

    for (int i = 0; i < sim.ops.order.size(); ++i)
    {
        int op = sim.ops.order[i];

        std::string operation;

        switch (op)
        {
        case 0:
            operation = "Flood warning";
            break;

        case 1:
            operation = "Open shelters";
            break;

        case 2:
            operation = "Clear safe routes";
            break;

        case 3:
            operation = "Prepare rescue boats";
            break;

        case 4:
            operation = "Evacuate hospitals";
            break;

        case 5:
            operation = "Evacuate schools";
            break;

        case 6:
            operation = "Evacuate households";
            break;

        case 7:
            operation = "Rescue isolated groups";
            break;

        case 8:
            operation = "Distribute relief";
            break;

        default:
            operation = "Unknown operation";
            break;
        }

        if (sim.ops.isActive(op, sim.tick))
            operation = fgc(46, operation);

        R.push_back(
            " " + std::to_string(i + 1) + ". " + operation
        );
    }
}

void UI::render()
{
    std::vector<std::string> L, R, B1, B2;
    buildMapLines(L);
    buildEventLines(L);
    buildStatsLines(R);
    buildPriorityLines(R);
    buildRouteLines(R);
    buildShelterLines(R);
    buildAdvisorLines(B1);
    buildAlgoLines(B2);

    std::ostringstream out;
    std::string status = sim.finished ? "FINISHED" : running ? "RUNNING" : "PAUSED";
    std::string bar = " FloodEscape BD  |  " + player + "  |  " + sim.scen.name + "  |  tick " + std::to_string(sim.tick) + "  |  water " +
                      f1(sim.flood.level, 2) + " m  |  " + status + "  |  flood speed x" + f1(kSpeeds[floodSpeedIdx]) + " ";
    out << paint(sim.finished ? 28 : running ? 22 : 238, 231, padTo(bar, 132)) << "\n";
    out << fgc(244, sim.scen.description) << "\n";
    size_t rows = std::max(L.size(), R.size());
    for (size_t i = 0; i < rows; ++i) out << padTo(i < L.size() ? L[i] : "", 68) << (i < R.size() ? R[i] : "") << "\n";
    size_t rows2 = std::max(B1.size(), B2.size());
    for (size_t i = 0; i < rows2; ++i) out << padTo(i < B1.size() ? B1[i] : "", 68) << (i < B2.size() ? B2[i] : "") << "\n";
    for (size_t i = 0; i < vizLines.size(); ++i) out << " " << vizLines[i] << "\n";
    out << fgc(226, message) << "\n";
    out << fgc(240, " menu  |  help |  export |  quit") << "\n";

    if (g_ansi)
    {
        std::string body = out.str(), res;
        for (size_t i = 0; i < body.size(); ++i)
        {
            if (body[i] == '\n') res += "\x1b[K";
            res += body[i];
        }
        std::cout << "\x1b[H" << res << "\x1b[J" << std::flush;
    }
    else
    {
        clearScreen();
        std::cout << out.str() << std::flush;
    }
}


void UI::setSpeed(int delta)
{
    floodSpeedIdx = std::max(0, std::min(5, floodSpeedIdx + delta));
    sim.flood.speedMult = kSpeeds[floodSpeedIdx];
    message = "Flood speed x" + f1(kSpeeds[floodSpeedIdx]) + " (applies from the next tick)";
}

void UI::autoplay()
{
    running = true;
    message = "RUNNING - press any key (Enter on Linux/macOS) to pause";
    while (running && !sim.finished)
    {
        sim.step();
        exporter.record(sim);
        render();
        for (int w = 0; w < 300 && running; w += 25)
        {
            if (keyPressed())
            {
                running = false;
                message = "Paused at tick " + std::to_string(sim.tick);
            }
            else sleepMs(25);
        }
    }
    running = false;
    if (sim.finished) message = "Mission finished.";
}

void UI::animate(const RouteResult& r, const std::string& title)
{
    int n = sim.graph.W * sim.graph.H;
    visitIndex.assign(n, -1);
    for (int k = 0; k < r.order.size(); ++k) visitIndex[r.order[k]] = k;
    vizPath.clear();
    for (SinglyLinkedList<int>::Node* p = r.path.head(); p; p = p->next) vizPath.push_back(p->val);
    overlayMode = 1;
    int total = r.order.size();
    int stepSize = std::max(1, total / 40);
    for (shown = 0; shown <= total; shown += stepSize)
    {
        message = title + ": exploring node " + std::to_string(std::min(shown, total)) + "/" + std::to_string(total);
        render();
        sleepMs(70);
    }
    shown = total + 1;
    message = title + (r.found ? ": shelter found - hops " + std::to_string(r.hops) + ", cost " + f1(r.cost) + ", visited " + std::to_string(total) + "Type 'home' to go back."
                       : ": no route found.");
}

void UI::runViz(const std::string& what)
{
    int from = sim.hottestNode();
    if (what == "regions")
    {
        overlayMode = 2;
        message = "Regions : letters = connected areas, dark red = isolated (no free shelter). Type 'home' to go back.";
        return;
    }
    if (what == "heap")
    {
        vizLines.clear();
        vizLines.push_back("MAX-HEAP array view, level by level (parent key >= child key):");
        const Heap<RiskEntry, HigherRisk>& h = sim.prio.heap();
        int idx = 0, level = 0;
        while (idx < h.size() && level < 4)
        {
            std::string row = "  L" + std::to_string(level) + ": ";
            for (int k = 0; k < (1 << level) && idx < h.size(); ++k, ++idx) row += sim.label(h.at(idx).node) + "(" + f1(h.at(idx).key) + ") ";
            vizLines.push_back(row);
            ++level;
        }
        message = "Heap shown below the panels.";
        return;
    }
    if (from < 0)
    {
        message = "No populated zone to route from.";
        return;
    }
    int alg = what == "bfs" ? 0 : what == "dijkstra" ? 1 : what == "dfs" ? 2 : -1;
    if (alg < 0)
    {
        message = "viz bfs | dfs | dijkstra | regions | heap";
        return;
    }
    RouteResult r = sim.runRoute(alg, from);
    animate(r, std::string(alg == 0 ? "BFS" : alg == 1 ? "Dijkstra" : "DFS") + " from " + sim.label(from));
}

void UI::showOps()
{
    vizLines.clear();
    vizLines.push_back("Topological order of evacuation operations (Kahn):");
    for (int i = 0; i < sim.ops.order.size(); ++i)
    {
        int op = sim.ops.order[i];
        std::string pre;
        for (int k = 0; k < OperationPlanner::depCount(); ++k)
        {
            int a, b;
            OperationPlanner::dep(k, a, b);
            if (b == op) pre += std::to_string(a) + " ";
        }
        vizLines.push_back("  " + std::to_string(op) + " " + padTo(OperationPlanner::name(op), 24) + " needs [" + (pre.empty() ? "-" : pre) + "]  " +
                           (sim.ops.act[op] >= 0 ? "starts t" + std::to_string(sim.ops.act[op]) : std::string("waiting for warning")));
    }
}

void UI::help()
{
    vizLines.clear();
    vizLines.push_back(fgc(51, "BASICS   ") + "Enter = 1 tick  | start | menu | reset | quit\n");
    vizLines.push_back(fgc(51, "CONTROL  ") + "+ / - flood speed | back\n ");
    vizLines.push_back(fgc(51, "REPORT   ") + "export | scores | name\n");
}

//report
void UI::showCard()
{
    cardShown = true;
    Simulation::ScoreCard c = sim.scoreCard();
    ScoreEntry e;
    e.scen = sim.scenarioIndex;
    e.score = c.score;
    e.ticks = c.tick;
    e.name = player;
    int rank = 1;
    {
        Heap<ScoreEntry, BetterScore> cp = board;
        while (!cp.empty())
        {
            ScoreEntry t = cp.pop();
            if (t.scen == e.scen && t.score > e.score) ++rank;
        }
    }
    board.push(e);
    saveScore(e);

    std::string bar(71, '-');
    cardPlain.clear();
    cardPlain.push_back("+" + bar + "+");
    cardPlain.push_back(boxLine("MISSION REPORT - " + sim.scen.name));
    cardPlain.push_back(boxLine("Commander " + player + "   finished at tick " + std::to_string(c.tick) + "   water " + f1(sim.flood.level, 2) + " m"));
    cardPlain.push_back(boxLine("GRADE " + c.grade + "     SCORE " + std::to_string(c.score) + " / 1000     leaderboard rank #" + std::to_string(rank)));
    cardPlain.push_back(boxLine("Population " + std::to_string(c.initial) + " | in shelters " + std::to_string(c.inShelters) + " | safe on high ground " +
                                std::to_string(c.safeLand) + " | still in danger " + std::to_string(c.danger)));
    cardPlain.push_back(boxLine("Sandbag teams used " + std::to_string(Simulation::SANDBAG_BUDGET - sim.sandbagsLeft) + "/" + std::to_string(Simulation::SANDBAG_BUDGET) +
                                " | boats " + std::to_string(sim.rescue.ring.size()) + " | DSA operations " + std::to_string(g_ops.total())));
    cardPlain.push_back("+" + bar + "+");
    cardColor = c.score >= 780 ? 46 : c.score >= 500 ? 226 : 196;
    drawCardLines();
    message = "Report saved automatically. Type 'export' to open it again, 'scores' for the leaderboard, 'menu' or 'reset' to play again.";
}

void UI::drawCardLines()
{
    vizLines.clear();
    for (size_t i = 0; i < cardPlain.size(); ++i) vizLines.push_back(fgc(cardColor, cardPlain[i]));
}

void UI::goHome()
{
    overlayMode = 0;
    viewMode = 0;
    vizLines.clear();
    if (cardShown) drawCardLines();
    message = "Back on the main screen.  Enter = next tick | start = auto-run | help = all commands";
}

void UI::exportNow(bool openBrowser, const std::string& htmlName)
{
    std::string name = htmlName.empty() ? std::string(DEFAULT_HTML_NAME) : htmlName;
    std::string page, err;
    if (!exporter.exportAll(sim, player, allScores(), cardPlain, name, page, err))
    {
        message = "Export failed: " + err;
        return;
    }
    if (openBrowser) ReportExporter::openFile(page);
    message = "Saved " + page + " (+ flood_map.svg, timeline.csv, events.csv, shelters.csv, summary.json ...)" +
              (openBrowser ? " - opening in your browser." : ".");
}


void UI::freshMission()
{
    vizLines.clear();
    overlayMode = 0;
    cardShown = false;
    cardPlain.clear();
    sim.flood.speedMult = kSpeeds[floodSpeedIdx];
    exporter.clear();
    exporter.record(sim);
}

bool UI::title(bool missionRunning)
{
    static const char* banner[6] =
    {
        R"( _____ _                 _ _____                            )",
        R"(|  ___| | ___   ___   __| | ____|___  ___ __ _ _ __   ___   )",
        R"(| |_  | |/ _ \ / _ \ / _` |  _| / __|/ __/ _` | '_ \ / _ \  )",
        R"(|  _| | | (_) | (_) | (_| | |___\__ \ (_| (_| | |_) |  __/  )",
        R"(|_|   |_|\___/ \___/ \__,_|_____|___/\___\__,_| .__/ \___|  )",
        R"(                                               |_|    B D  )"
    };
    static const int shade[6] = {51, 45, 39, 33, 27, 21};
    for (;;)
    {
        clearScreen();
        std::cout << "\n" << fgc(45, "  ~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^") << "\n\n";
        for (int i = 0; i < 6; ++i) std::cout << "   " << fgc(shade[i], banner[i]) << "\n";
        std::cout << "\n     " << fgc(250, "Dynamic Flood Evacuation & Survival Simulator") << "\n"
                  << "     " << fgc(244, "Bangladesh flood scenarios") << "\n\n"
                  << fgc(45, "  ~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^~^") << "\n\n"
                  << "   Commander: " << fgc(226, player) << "      (type  n  to change name)\n\n";
        if (missionRunning)
            std::cout << "    " << paint(28, 231, " [r] ") << " " << fgc(46, "Resume current mission") << fgc(244, "   (or just press Enter)") << "\n\n";
        std::cout << "   Choose a mission:\n\n";
        for (int i = 0; i < ScenarioFactory::count(); ++i)
        {
            int best = bestScore(i);
            std::cout << "    " << paint(24, 159, " " + std::to_string(i + 1) + " ") << " " << padTo(ScenarioFactory::def(i).name, 32)
                      << fgc(best ? 226 : 244, best ? "best score " + std::to_string(best) : std::string("not played yet")) << "\n"
                      << "        " << fgc(244, clip(ScenarioFactory::def(i).description, 100)) << "\n";
        }
        std::cout << "\n    " << fgc(51, "[h]") << " how to play     " << fgc(51, "[n]") << " change name     " << fgc(51, "[q]") << " quit game\n\n   > " << std::flush;
        std::string in;
        if (!std::getline(std::cin, in)) return false;
        if (in == "q" || in == "5") return false;
        if (missionRunning && (in.empty() || in == "r")) return true;
        if (in == "n")
        {
            std::cout << "   Enter your name: " << std::flush;
            std::string nm;
            std::getline(std::cin, nm);
            for (size_t i = 0; i < nm.size(); ++i) if (nm[i] == ' ') nm[i] = '_';
            if (!nm.empty()) player = nm.substr(0, 14);
        }
        else if (in == "h")
        {
            std::cout << "\n   YOU ARE THE EMERGENCY COMMANDER.\n"
                      "   * The flood rises every tick. Press <Enter> to advance, or type 'start' to auto-run.\n"
                      "   * The map shows risk by colour. The SMART ADVISOR tells you what to do next.\n"
                      "   * 'sandbag auto' protects a road people need. 'pin CODE' forces a location to the front.\n"
                      "   * Use 'view urgency' to see which groups will be cut off first.\n"
                      "   * Type 'home' at any time to return to the main screen, 'menu' for this screen.\n"
                      "   * Your score = lives saved (90%) + speed (10%). Beat your best on the leaderboard!\n\n   Press Enter..." << std::flush;
            std::string tmp;
            std::getline(std::cin, tmp);
        }
        else if (in.size() == 1 && in[0] >= '1' && in[0] <= '4')
        {
            sim.loadScenario(in[0] - '1');
            freshMission();
            return true;
        }
    }
}

// commands
void UI::handle(const std::string& line, bool& quit)
{
    std::istringstream is(line);
    std::string cmd;
    is >> cmd;
    if (cmd.empty()) cmd = "step";
    if (cmd == "quit" || cmd == "exit" || cmd == "q")
    {
        quit = true;
        return;
    }
    if (cmd == "start" || cmd == "resume" || cmd == "go")
    {
        overlayMode = 0;
        vizLines.clear();
        autoplay();
        return;
    }
    if (cmd == "pause")
    {
        message = "Pause = press a key while 'start' is running.";
        return;
    }
    if (cmd == "step" || cmd == "s")
    {
        int n = 1;
        is >> n;
        n = std::max(1, std::min(n, 200));
        overlayMode = 0;
        if (!vizLines.empty() && !cardShown) vizLines.clear();
        for (int i = 0; i < n && !sim.finished; ++i)
        {
            sim.step();
            exporter.record(sim);
        }
        message = sim.finished ? "Mission finished." : "Tick " + std::to_string(sim.tick);
    }
    else if (cmd == "reset")
    {
        sim.reset();
        freshMission();
        message = "Mission restarted.";
    }
    else if (cmd == "menu")
    {
        if (!title(true)) quit = true;
    }
    else if (cmd == "scen")
    {
        int k = 0;
        is >> k;
        if (k < 1 || k > 4)
        {
            message = "scen 1..4  (1 riverine, 2 haor, 3 coastal, 4 urban)";
            return;
        }
        sim.loadScenario(k - 1);
        freshMission();
        message = "Loaded " + sim.scen.name;
    }
    else if (cmd == "+") setSpeed(1);
    else if (cmd == "-") setSpeed(-1);
    else if (cmd == "back")
    {
        overlayMode = 0;
        message = sim.stepBack() ? "Rewound to tick " + std::to_string(sim.tick) : "No earlier state.";
        cardShown = sim.finished;
    }
    else if (cmd == "fwd")
    {
        overlayMode = 0;
        message = sim.stepForward() ? "Forward to tick " + std::to_string(sim.tick) : "Already at the latest state.";
    }
    else if (cmd == "undo") message = sim.undoParam();
    else if (cmd == "whatif")
    {
        std::string name;
        double v = 0;
        is >> name >> v;
        std::string r = sim.setParam(name, v);
        message = r == "ok" ? "What-if applied: " + name + " = " + f1(v, 2) : r;
    }
    else if (cmd == "event")
    {
        std::string e;
        is >> e;
        EventType t;
        if (e == "rain") t = EventType::HeavyRain;
        else if (e == "road") t = EventType::RoadFlood;
        else if (e == "close") t = EventType::ShelterClosure;
        else if (e == "full") t = EventType::ShelterFull;
        else if (e == "trapped") t = EventType::TrappedPopulation;
        else if (e == "boat") t = EventType::BoatDeployed;
        else
        {
            message = "event rain|road|close|full|trapped|boat";
            return;
        }
        sim.triggerEvent(t);
        message = std::string("Event triggered: ") + eventName(t);
    }
    else if (cmd == "sandbag")
    {
        std::string a;
        is >> a;
        std::string r;
        if (a == "auto") r = sim.autoSandbag();
        else
        {
            int x = -1, y = -1;
            std::istringstream t(a);
            t >> x;
            is >> y;
            r = (x < 0 || y < 0) ? "usage: sandbag auto   or   sandbag X Y" : sim.placeSandbag(x, y);
        }
        message = r == "ok" ? "Sandbag wall built! " + std::to_string(sim.sandbagsLeft) + " teams left." : "Sandbag: " + r;
    }
    else if (cmd == "pin")
    {
        int c = 0;
        is >> c;
        std::string r = sim.pinLocation(c);
        message = r == "ok" ? "Pinned " + std::to_string(c) + " (shown with *)." : r;
    }
    else if (cmd == "unpin")
    {
        sim.clearPins();
        message = "Pins cleared.";
    }
    else if (cmd == "view")
    {
        std::string v;
        is >> v;
        viewMode = v == "depth" ? 1 : v == "pop" ? 2 : v == "urgency" ? 3 : 0;
        overlayMode = 0;
        message = viewMode ? "View: " + v : "Normal view.";
    }
    else if (cmd == "advice")
    {
        vizLines.clear();
        std::vector<std::string> a = sim.advice();
        for (size_t i = 0; i < a.size(); ++i) vizLines.push_back(a[i]);
    }
    else if (cmd == "formula")
    {
        std::string f;
        std::getline(is, f);
        std::string msg;
        sim.setFormula(f, msg);
        message = msg == "ok" ? "Formula accepted (infix -> postfix/prefix, evaluated with stacks)." : "Formula rejected: " + msg;
    }
    else if (cmd == "find")
    {
        int c = 0;
        is >> c;
        vizLines.clear();
        vizLines.push_back(sim.findLocation(c));
        message = "BST search done.";
    }
    else if (cmd == "fit")
    {
        int need = 0;
        is >> need;
        int si = sim.shelters.bestFit(need, sim.tick);
        vizLines.clear();
        vizLines.push_back(si < 0 ? "No shelter has " + std::to_string(need) + " free places." :
                           "Best-fit shelter for " + std::to_string(need) + " people: " + sim.label(sim.shelters.list[si].node) +
                           " (free " + std::to_string(sim.shelters.freeCapacity(si, sim.tick)) + ") - BST ceiling query");
    }
    else if (cmd == "range")
    {
        int a = 0, b = 0;
        is >> a >> b;
        a = std::max(0, std::min(a, sim.graph.H - 1));
        b = std::max(a, std::min(b, sim.graph.H - 1));
        vizLines.clear();
        vizLines.push_back("BIT range query rows " + std::to_string(a) + ".." + std::to_string(b) + ": on land " + std::to_string(sim.pop.remainingInRows(sim.graph, a, b)) +
                           ", evacuated from there " + std::to_string(sim.pop.evacuatedInRows(sim.graph, a, b)));
    }
    else if (cmd == "viz")
    {
        std::string w;
        is >> w;
        runViz(w);
    }
    else if (cmd == "compare")
    {
        vizLines = sim.compareRoutes(sim.hottestNode());
        message = "Routing algorithm comparison done.";
    }
    else if (cmd == "sorts")
    {
        DynArray<RiskEntry> v;
        for (int i = 0; i < sim.graph.W * sim.graph.H; ++i)
            if (isLand(sim.graph.nodes[i].type)) v.push(RiskEntry(i, sim.riskVal[i], sim.pop.total(i)));
        vizLines = sim.prio.compareSorts(v);
        message = "Sorting comparison on all land zones.";
    }
    else if (cmd == "ops") showOps();
    else if (cmd == "scores")
    {
        vizLines.clear();
        std::vector<ScoreEntry> t = top(sim.scenarioIndex, 5);
        vizLines.push_back("LEADERBOARD - " + sim.scen.name + " (max-heap of saved scores)");
        for (size_t i = 0; i < t.size(); ++i) vizLines.push_back("  #" + std::to_string(i + 1) + "  " + padTo(t[i].name, 15) + " score " + std::to_string(t[i].score) + "  (tick " + std::to_string(t[i].ticks) + ")");
        if (t.empty()) vizLines.push_back("  no scores yet - finish a mission!");
    }
    else if (cmd == "export" || cmd == "report" || cmd == "dashboard")
    {
        std::string nm;
        std::getline(is >> std::ws, nm);
        exportNow(true, ReportExporter::cleanName(nm));
    }
    else if (cmd == "name")
    {
        std::string nm;
        is >> nm;
        if (!nm.empty())
        {
            player = nm.substr(0, 14);
            message = "Commander name: " + player;
        }
    }
    else if (cmd == "home" || cmd == "main" || cmd == "clear") goHome();
    else if (cmd == "help" || cmd == "?") help();
    else message = "Unknown command. Type 'help'.";
}

void UI::run()
{
    consoleInit();
    loadScores();
    if (!title(false)) return;
    help();
    message = "Press <Enter> to advance one tick, or type 'start'. Type 'export' any time to open the report!";
    bool quit = false;
    while (!quit)
    {
        render();
        std::cout << fgc(46, "command> ") << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) break;
        handle(line, quit);
        if (!quit) exporter.record(sim);
        if (sim.finished && !cardShown && !quit)
        {
            showCard();
            exportNow(true);
        }
    }
    std::cout << "\nGoodbye, Commander " << player << ".\n";
}

int main()
{
    Simulation sim;
    UI ui(sim);
    ui.run();
    return 0;
}
