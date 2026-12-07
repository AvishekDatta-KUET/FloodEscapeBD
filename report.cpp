#include "report.h"
#include "dashboard_html.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <set>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

static std::string num(double v, int p = 2)
{
    char b[40];
    snprintf(b, sizeof b, "%.*f", p, v);
    return b;
}

static std::string jstr(const std::string& s)
{
    std::string o = "\"";
    for (size_t i = 0; i < s.size(); ++i)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '<') o += "\\u003c";
        else if (c == '>') o += "\\u003e";
        else if (c == '&') o += "\\u0026";
        else if (c < 32)
        {
            char b[8];
            snprintf(b, sizeof b, "\\u%04x", c);
            o += b;
        }
        else o += (char)c;
    }
    return o + "\"";
}
static std::string csvq(const std::string& s)
{
    if (s.find_first_of(",\"\n") == std::string::npos) return s;
    std::string o = "\"";
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '"') o += '"';
        o += s[i];
    }
    return o + "\"";
}
static std::string xmlEsc(const std::string& s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '&') o += "&amp;";
        else if (s[i] == '<') o += "&lt;";
        else if (s[i] == '>') o += "&gt;";
        else o += s[i];
    }
    return o;
}
static std::string path(const char* file)
{
    return std::string(ReportExporter::dir()) + "/" + file;
}
static std::string nowText()
{
    time_t t = time(nullptr);
    char b[64];
    strftime(b, sizeof b, "%d %b %Y, %H:%M", localtime(&t));
    return b;
}
static char typeChar(CellType t)
{
    switch (t)
    {
    case CellType::River:
        return '~';
    case CellType::Empty:
        return '.';
    case CellType::Road:
        return '=';
    case CellType::House:
        return 'h';
    case CellType::School:
        return 'S';
    case CellType::Hospital:
        return 'M';
    default:
        return 'A';
    }
}
static int shelterStatus(const ShelterSystem& sh, int si, int tick)
{
    const ShelterInfo& s = sh.list[si];
    if (s.floodClosed) return 3;
    if (tick < s.closedUntil) return 2;
    if (tick < s.fullUntil || sh.freeCapacity(si, tick) == 0) return 1;
    return 0;
}
static const char* statusName(int s)
{
    return s == 0 ? "OPEN" : s == 1 ? "FULL" : s == 2 ? "CLOSED" : "FLOODED";
}
static const char* levelName(int l)
{
    return l == 0 ? "SAFE" : l == 1 ? "WARN" : l == 2 ? "DANGER" : "CRIT";
}

static bool makeDir(const char* d)
{
#ifdef _WIN32
    _mkdir(d);
#else
    mkdir(d, 0755);
#endif
    std::ofstream t(std::string(d) + "/.write_test");
    bool ok = (bool)t;
    t.close();
    std::remove((std::string(d) + "/.write_test").c_str());
    return ok;
}


void ReportExporter::record(Simulation& sim)
{
    int t = sim.tick;
    if (t < 0) return;
    if ((int)frames_.size() <= t) frames_.resize(t + 1);
    Frame& f = frames_[t];
    f = Frame();
    f.valid = true;
    f.tick = t;
    f.level = sim.flood.level;

    const int n = sim.graph.W * sim.graph.H;
    static const char* B36 = "0123456789abcdefghijklmnopqrstuvwxyz";
    f.depth.assign(n, '0');
    f.blocked.assign(n, '0');
    for (int i = 0; i < n; ++i)
    {
        int q = (int)(sim.depth[i] * 8.0 + 0.5);
        if (q > 35) q = 35;
        if (q < 0) q = 0;
        f.depth[i] = B36[q];
        if (sim.graph.nodes[i].type == CellType::Road) f.blocked[i] = !sim.pass[i] ? '1' : (sim.sandbag[i] ? '2' : '0');
        int p = sim.pop.total(i);
        if (p > 0)
        {
            f.pop.push_back(i);
            f.pop.push_back(p);
        }
    }
    for (int i = 0; i < sim.rescue.ring.size(); ++i)
    {
        int c = sim.rescue.ring.at(i).cellAt(t);
        if (c >= 0) f.boats.push_back(c);
    }
    for (SinglyLinkedList<int>::Node* p = sim.currentRoute.head(); p; p = p->next) f.route.push_back(p->val);
    for (int si = 0; si < sim.shelters.list.size(); ++si)
    {
        const ShelterInfo& s = sim.shelters.list[si];
        std::vector<int> r;
        r.push_back(s.occupancy);
        r.push_back(s.reserved);
        r.push_back(s.capacity);
        r.push_back(shelterStatus(sim.shelters, si, t));
        f.shelters.push_back(r);
    }
    const Stats& s = sim.stats.cur;
    f.st[0] = s.remaining;
    f.st[1] = s.evacuated;
    f.st[2] = s.inTransit;
    f.st[3] = s.inShelters;
    f.st[4] = s.trapped;
    f.st[5] = s.blockedRoads;
    f.st[6] = s.activeShelters;
    f.st[7] = s.boatsBusy;
    f.st[8] = s.boatsTotal;
    f.st[9] = s.regions;
    f.st[10] = s.isolatedGroups;
    for (int i = 0; i < sim.topList.size() && i < 6; ++i)
    {
        const RiskEntry& e = sim.topList[i];
        PrioRow r;
        r.label = sim.label(e.node);
        r.risk = e.risk;
        r.pop = e.pop;
        r.level = (int)sim.riskLevel[e.node];
        r.slack = sim.slack[e.node];
        f.prio.push_back(r);
    }
}

std::vector<std::pair<int, std::string> > ReportExporter::cleanEvents(const Simulation& sim) const
{
    std::vector<std::pair<int, std::string> > out;
    std::set<std::pair<int, std::string> > seen;
    const std::vector<std::pair<int, std::string> >& all = sim.elog.all();
    for (size_t i = 0; i < all.size(); ++i)
    {
        const std::string& m = all[i].second;
        if (all[i].first > sim.tick) continue;
        if (m.compare(0, 2, "<<") == 0 || m.compare(0, 2, ">>") == 0) continue;
        if (seen.insert(all[i]).second) out.push_back(all[i]);
    }
    return out;
}


bool ReportExporter::writeDashboard(Simulation& sim, const std::string& player, const std::vector<LbRow>& board,
                                    const std::vector<std::string>& files, const std::string& file) const
{
    std::ofstream o(file.c_str(), std::ios::binary);
    if (!o) return false;
    const int W = sim.graph.W, H = sim.graph.H, n = W * H;
    Simulation::ScoreCard sc = sim.scoreCard();

    std::ostringstream j;
    j << "{\n\"meta\":{";
    j << "\"title\":\"FloodEscape BD\",\"scenario\":" << jstr(sim.scen.name) << ",\"description\":" << jstr(sim.scen.description)
      << ",\"player\":" << jstr(player) << ",\"W\":" << W << ",\"H\":" << H << ",\"generated\":" << jstr(nowText())
      << ",\"boatsTotal\":" << sim.rescue.ring.size() << ",\"finished\":" << (sim.finished ? "true" : "false")
      << ",\"score\":" << sc.score << ",\"grade\":" << jstr(sc.grade) << ",\"bstHeight\":" << sim.shelters.locationBST.height()
      << ",\"sc\":{\"initial\":" << sc.initial << ",\"inShelters\":" << sc.inShelters << ",\"safeLand\":" << sc.safeLand
      << ",\"danger\":" << sc.danger << ",\"tick\":" << sc.tick << "}"
      << ",\"formula\":{\"infix\":" << jstr(sim.risk.infix()) << ",\"postfix\":" << jstr(sim.risk.postfixString()) << "}"
      << ",\"ops\":{\"bfs\":" << g_ops.bfs << ",\"dfs\":" << g_ops.dfs << ",\"dijkstra\":" << g_ops.dijkstra << ",\"heap\":" << g_ops.heap
      << ",\"sort\":" << (g_ops.sortCmp + g_ops.sortSwap) << ",\"bst\":" << g_ops.bst << ",\"bit\":" << g_ops.bit << ",\"expr\":" << g_ops.expr
      << ",\"topo\":" << g_ops.topo << ",\"total\":" << g_ops.total() << "}},\n";

    j << "\"types\":\"";
    for (int i = 0; i < n; ++i) j << typeChar(sim.graph.nodes[i].type);
    j << "\",\n\"labels\":[";
    for (int i = 0; i < n; ++i) j << (i ? "," : "") << jstr(sim.graph.nodes[i].code > 0 ? sim.label(i) : std::string());
    j << "],\n\"shelters\":[";
    for (int si = 0; si < sim.shelters.list.size(); ++si)
        j << (si ? "," : "") << "{\"cell\":" << sim.shelters.list[si].node << ",\"label\":" << jstr(sim.label(sim.shelters.list[si].node)) << "}";
    j << "],\n\"frames\":[\n";
    bool first = true;
    for (size_t k = 0; k < frames_.size(); ++k)
    {
        const Frame& f = frames_[k];
        if (!f.valid || f.tick > sim.tick) continue;
        if (!first) j << ",\n";
        first = false;
        j << "{\"t\":" << f.tick << ",\"lv\":" << num(f.level, 3) << ",\"d\":\"" << f.depth << "\",\"k\":\"" << f.blocked << "\",\"p\":[";
        for (size_t i = 0; i < f.pop.size(); ++i) j << (i ? "," : "") << f.pop[i];
        j << "],\"b\":[";
        for (size_t i = 0; i < f.boats.size(); ++i) j << (i ? "," : "") << f.boats[i];
        j << "],\"r\":[";
        for (size_t i = 0; i < f.route.size(); ++i) j << (i ? "," : "") << f.route[i];
        j << "],\"sh\":[";
        for (size_t i = 0; i < f.shelters.size(); ++i)
        {
            j << (i ? "," : "") << "[" << f.shelters[i][0] << "," << f.shelters[i][1] << "," << f.shelters[i][2] << "," << f.shelters[i][3] << "]";
        }
        j << "],\"s\":[";
        for (int i = 0; i < 11; ++i) j << (i ? "," : "") << f.st[i];
        j << "],\"q\":[";
        for (size_t i = 0; i < f.prio.size(); ++i)
            j << (i ? "," : "") << "[" << jstr(f.prio[i].label) << "," << num(f.prio[i].risk, 2) << "," << f.prio[i].pop << "," << f.prio[i].level << "," << num(f.prio[i].slack, 1) << "]";
        j << "]}";
    }
    j << "\n],\n\"events\":[";
    std::vector<std::pair<int, std::string> > ev = cleanEvents(sim);
    for (size_t i = 0; i < ev.size(); ++i) j << (i ? "," : "") << "[" << ev[i].first << "," << jstr(ev[i].second) << "]";

    // leaderboard for this scenario (best first), mark the current run
    std::vector<LbRow> rows;
    for (size_t i = 0; i < board.size(); ++i) if (board[i].scen == sim.scenarioIndex) rows.push_back(board[i]);
    std::stable_sort(rows.begin(), rows.end(), [](const LbRow& a, const LbRow& b)
    {
        return a.score > b.score;
    });
    j << "],\n\"leaderboard\":[";
    bool marked = false;
    for (size_t i = 0; i < rows.size() && i < 8; ++i)
    {
        bool me = !marked && sim.finished && rows[i].name == player && rows[i].score == sc.score;
        if (me) marked = true;
        j << (i ? "," : "") << "{\"name\":" << jstr(rows[i].name) << ",\"score\":" << rows[i].score << ",\"ticks\":" << rows[i].ticks << ",\"me\":" << (me ? "true" : "false") << "}";
    }
    j << "],\n\"files\":[";
    for (size_t i = 0; i < files.size(); ++i) j << (i ? "," : "") << jstr(files[i]);
    j << "]\n}";

    o << dashboardPre() << j.str() << dashboardPost();
    return (bool)o;
}

void ReportExporter::writeCsvs(Simulation& sim, const std::vector<LbRow>& board) const
{
    {
        // timeline.csv
        std::ofstream o(path("timeline.csv").c_str());
        o << "tick,water_level_m,population,on_land,evacuated,in_transit,in_shelters,trapped,blocked_roads,active_shelters,boats_busy,boats_total,regions,isolated_groups\n";
        for (size_t k = 0; k < frames_.size(); ++k)
        {
            const Frame& f = frames_[k];
            if (!f.valid || f.tick > sim.tick) continue;
            o << f.tick << ',' << num(f.level, 3) << ',' << sim.pop.initialTotal;
            o << ',' << f.st[0] << ',' << f.st[1] << ',' << f.st[2] << ',' << f.st[3] << ',' << f.st[4] << ',' << f.st[5] << ',' << f.st[6]
              << ',' << f.st[7] << ',' << f.st[8] << ',' << f.st[9] << ',' << f.st[10] << "\n";
        }
    }
    {
        // events.csv
        std::ofstream o(path("events.csv").c_str());
        o << "tick,event\n";
        std::vector<std::pair<int, std::string> > ev = cleanEvents(sim);
        for (size_t i = 0; i < ev.size(); ++i) o << ev[i].first << ',' << csvq(ev[i].second) << "\n";
    }
    {
        // shelters.csv
        std::ofstream o(path("shelters.csv").c_str());
        o << "shelter,x,y,capacity,inside,arriving,free,status\n";
        for (int si = 0; si < sim.shelters.list.size(); ++si)
        {
            const ShelterInfo& s = sim.shelters.list[si];
            const Node& nd = sim.graph.nodes[s.node];
            o << sim.label(s.node) << ',' << nd.x << ',' << nd.y << ',' << s.capacity << ',' << s.occupancy << ',' << s.reserved << ','
              << sim.shelters.freeCapacity(si, sim.tick) << ',' << statusName(shelterStatus(sim.shelters, si, sim.tick)) << "\n";
        }
    }
    {
        // priority_queue.csv
        std::ofstream o(path("priority_queue.csv").c_str());
        o << "rank,zone,x,y,people,risk,priority_key,level,spare_ticks\n";
        for (int i = 0; i < sim.topList.size(); ++i)
        {
            const RiskEntry& e = sim.topList[i];
            const Node& nd = sim.graph.nodes[e.node];
            o << (i + 1) << ',' << sim.label(e.node) << ',' << nd.x << ',' << nd.y << ',' << e.pop << ',' << num(e.risk, 2) << ',' << num(e.key, 2) << ','
              << levelName((int)sim.riskLevel[e.node]) << ',' << num(sim.slack[e.node], 1) << "\n";
        }
    }
    {
        // leaderboard.csv
        std::ofstream o(path("leaderboard.csv").c_str());
        o << "scenario,rank,commander,score,ticks\n";
        for (int sc = 0; sc < ScenarioFactory::count(); ++sc)
        {
            std::vector<LbRow> rows;
            for (size_t i = 0; i < board.size(); ++i) if (board[i].scen == sc) rows.push_back(board[i]);
            std::stable_sort(rows.begin(), rows.end(), [](const LbRow& a, const LbRow& b)
            {
                return a.score > b.score;
            });
            for (size_t i = 0; i < rows.size(); ++i) o << csvq(ScenarioFactory::def(sc).name) << ',' << (i + 1) << ',' << csvq(rows[i].name) << ',' << rows[i].score << ',' << rows[i].ticks << "\n";
        }
    }
}

void ReportExporter::writeSvg(Simulation& sim, const std::string& file) const
{
    std::ofstream o(file.c_str());
    const int W = sim.graph.W, H = sim.graph.H, S = 30, top = 58, bottom = 46;
    const int width = W * S, height = H * S + top + bottom;
    o << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << " " << height << "\" font-family=\"Segoe UI,Arial,sans-serif\">\n";
    o << "<rect width=\"100%\" height=\"100%\" fill=\"#0a1020\"/>\n";
    o << "<text x=\"16\" y=\"26\" font-size=\"20\" font-weight=\"700\" fill=\"#e8eefb\">FloodEscape BD - " << xmlEsc(sim.scen.name) << "</text>\n";
    o << "<text x=\"16\" y=\"46\" font-size=\"13\" fill=\"#8da1c7\">Tick " << sim.tick << "  |  water level " << num(sim.flood.level, 2) << " m  |  blocked roads " << sim.stats.cur.blockedRoads
      << "  |  evacuated " << sim.stats.cur.evacuated << " of " << sim.pop.initialTotal << "</text>\n";
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        {
            int i = y * W + x;
            const Node& nd = sim.graph.nodes[i];
            int X = x * S, Y = top + y * S;
            double d = sim.depth[i];
            const char* fill = "#2f4a33";
            switch (nd.type)
            {
            case CellType::River:
                fill = "#1d4ed8";
                break;
            case CellType::Road:
                fill = !sim.pass[i] ? "#7f1d1d" : "#454d5e";
                break;
            case CellType::House:
                fill = "#c2410c";
                break;
            case CellType::School:
                fill = "#fde68a";
                break;
            case CellType::Hospital:
                fill = "#f8fafc";
                break;
            case CellType::Shelter:
                fill = "#22c55e";
                break;
            default:
                break;
            }
            o << "<rect x=\"" << X << "\" y=\"" << Y << "\" width=\"" << S << "\" height=\"" << S << "\" fill=\"" << fill << "\" stroke=\"#0a1020\" stroke-opacity=\".35\"/>\n";
            if (nd.type == CellType::Hospital) o << "<path d=\"M" << X + 13 << " " << Y + 6 << "h4v7h7v4h-7v7h-4v-7h-7v-4h7z\" fill=\"#dc2626\"/>\n";
            if (nd.type == CellType::Shelter) o << "<text x=\"" << X + S / 2 << "\" y=\"" << Y + 20 << "\" font-size=\"15\" font-weight=\"800\" text-anchor=\"middle\" fill=\"#052e16\">A</text>\n";
            if (nd.type == CellType::School) o << "<text x=\"" << X + S / 2 << "\" y=\"" << Y + 20 << "\" font-size=\"15\" font-weight=\"800\" text-anchor=\"middle\" fill=\"#92400e\">S</text>\n";
            if (nd.type == CellType::Road && !sim.pass[i]) o << "<path d=\"M" << X + 7 << " " << Y + 7 << "l16 16M" << X + 23 << " " << Y + 7 << "l-16 16\" stroke=\"#fecaca\" stroke-width=\"2.5\" stroke-linecap=\"round\"/>\n";
            if (nd.type != CellType::River && d > 0.02)
            {
                double op = 0.18 + d * 0.5;
                if (op > 0.78) op = 0.78;
                o << "<rect x=\"" << X << "\" y=\"" << Y << "\" width=\"" << S << "\" height=\"" << S << "\" fill=\"#38bdf8\" opacity=\"" << num(op, 2) << "\"/>\n";
            }
            int p = sim.pop.total(i);
            if (p > 0 && nd.type != CellType::Road)
            {
                const char* c = p <= 8 ? "#22c55e" : p <= 15 ? "#facc15" : p <= 30 ? "#fb923c" : "#ef4444";
                o << "<circle cx=\"" << X + S - 8 << "\" cy=\"" << Y + 8 << "\" r=\"8\" fill=\"" << c << "\" stroke=\"#0a1020\"/>"
                  << "<text x=\"" << X + S - 8 << "\" y=\"" << Y + 11.5 << "\" font-size=\"9\" font-weight=\"800\" text-anchor=\"middle\" fill=\"#06210f\">" << (p > 99 ? 99 : p) << "</text>\n";
            }
        }
    int ly = top + H * S + 26;
    const char* names[8] = {"River", "Road", "Blocked road", "House", "School", "Hospital", "Shelter", "Flood water"};
    const char* cols[8] = {"#1d4ed8", "#454d5e", "#7f1d1d", "#c2410c", "#fde68a", "#f8fafc", "#22c55e", "#38bdf8"};
    int lx = 16;
    for (int k = 0; k < 8; ++k)
    {
        o << "<rect x=\"" << lx << "\" y=\"" << ly - 11 << "\" width=\"14\" height=\"14\" rx=\"3\" fill=\"" << cols[k] << "\"/><text x=\"" << lx + 20 << "\" y=\"" << ly << "\" font-size=\"12\" fill=\"#c6d4f0\">" << names[k] << "</text>\n";
        lx += 20 + 8 * (int)std::string(names[k]).size() + 18;
    }
    o << "</svg>\n";
}

// ------------------------------------------------------------ summary / text --
void ReportExporter::writeSummary(Simulation& sim, const std::string& player, const std::vector<std::string>& files) const
{
    Simulation::ScoreCard c = sim.scoreCard();
    std::ofstream o(path("summary.json").c_str());
    o << "{\n  \"project\": \"FloodEscape BD\",\n  \"scenario\": " << jstr(sim.scen.name) << ",\n  \"commander\": " << jstr(player)
      << ",\n  \"generated\": " << jstr(nowText()) << ",\n  \"mission_finished\": " << (sim.finished ? "true" : "false")
      << ",\n  \"tick\": " << c.tick << ",\n  \"water_level_m\": " << num(sim.flood.level, 2)
      << ",\n  \"score\": " << c.score << ",\n  \"grade\": " << jstr(c.grade)
      << ",\n  \"population\": {\"total\": " << c.initial << ", \"in_shelters\": " << c.inShelters << ", \"safe_on_high_ground\": " << c.safeLand << ", \"still_in_danger\": " << c.danger << "}"
      << ",\n  \"risk_formula\": {\"infix\": " << jstr(sim.risk.infix()) << ", \"postfix\": " << jstr(sim.risk.postfixString()) << ", \"prefix\": " << jstr(sim.risk.prefixString()) << "}"
      << ",\n  \"dsa_operations\": {\"bfs\": " << g_ops.bfs << ", \"dfs\": " << g_ops.dfs << ", \"dijkstra\": " << g_ops.dijkstra << ", \"heap\": " << g_ops.heap
      << ", \"sort_compare_swap\": " << (g_ops.sortCmp + g_ops.sortSwap) << ", \"bst\": " << g_ops.bst << ", \"bit\": " << g_ops.bit << ", \"expression\": " << g_ops.expr
      << ", \"topological\": " << g_ops.topo << ", \"total\": " << g_ops.total() << "}"
      << ",\n  \"files\": [";
    for (size_t i = 0; i < files.size(); ++i) o << (i ? ", " : "") << jstr(files[i]);
    o << "]\n}\n";
}

void ReportExporter::writeText(Simulation& sim, const std::string& player, const std::vector<std::string>& card) const
{
    std::ofstream o(path("report.txt").c_str());
    o << "FloodEscape BD - mission report\n===============================\n";
    o << "Scenario : " << sim.scen.name << "\nCommander: " << player << "\nGenerated: " << nowText() << "\nRisk formula: " << sim.risk.infix() << "\n\n";
    if (card.empty())
    {
        Simulation::ScoreCard c = sim.scoreCard();
        o << "(mission not finished) tick " << c.tick << ", score so far " << c.score << ", grade " << c.grade << "\n";
    }
    else for (size_t i = 0; i < card.size(); ++i) o << card[i] << "\n";
    o << "\nEVENT LOG\n---------\n";
    std::vector<std::pair<int, std::string> > ev = cleanEvents(sim);
    char b[16];
    for (size_t i = 0; i < ev.size(); ++i)
    {
        snprintf(b, sizeof b, "[t%03d] ", ev[i].first);
        o << b << ev[i].second << "\n";
    }
}


//export
bool ReportExporter::exportAll(Simulation& sim, const std::string& player, const std::vector<LbRow>& board,
                               const std::vector<std::string>& card, const std::string& htmlName,
                               std::string& dashboardPath, std::string& err)
{
    if (!makeDir(dir()))
    {
        err = std::string("cannot write to folder ") + dir();
        return false;
    }
    bool have = false;
    for (size_t k = 0; k < frames_.size(); ++k) if (frames_[k].valid && frames_[k].tick <= sim.tick) have = true;
    if (!have) record(sim);

    std::vector<std::string> files;
    files.push_back("flood_map.svg");
    files.push_back("timeline.csv");
    files.push_back("events.csv");
    files.push_back("shelters.csv");
    files.push_back("priority_queue.csv");
    files.push_back("leaderboard.csv");
    files.push_back("summary.json");
    files.push_back("report.txt");

    std::string fileName = cleanName(htmlName) + ".html";
    dashboardPath = path(fileName.c_str());
    if (!writeDashboard(sim, player, board, files, dashboardPath))
    {
        err = "cannot write " + fileName;
        return false;
    }
    writeCsvs(sim, board);
    writeSvg(sim, path("flood_map.svg"));
    writeSummary(sim, player, files);
    writeText(sim, player, card);
    return true;
}

std::string ReportExporter::cleanName(const std::string& raw)
{
    std::string o;
    for (size_t i = 0; i < raw.size(); ++i)
    {
        char ch = raw[i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-') o += ch;
        else if (ch == ' ') o += '_';
    }
    if (o.size() > 40) o = o.substr(0, 40);
    return o.empty() ? std::string(DEFAULT_HTML_NAME) : o;
}

void ReportExporter::openFile(const std::string& p)
{
#ifdef _WIN32
    std::string w = p;
    for (size_t i = 0; i < w.size(); ++i) if (w[i] == '/') w[i] = '\\';
    std::string cmd = "start \"\" \"" + w + "\"";
#elif defined(__APPLE__)
    std::string cmd = "open \"" + p + "\" >/dev/null 2>&1 &";
#else
    std::string cmd = "xdg-open \"" + p + "\" >/dev/null 2>&1 &";
#endif
    if (system(cmd.c_str()) != 0)
    {

    }
}
