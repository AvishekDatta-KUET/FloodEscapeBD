#pragma once
#include "data_structures.h"
#include <string>
#include <vector>
#include <cstdio>



enum class CellType : char { Empty, River, Road, House, School, Hospital, Shelter };
enum class RiskLevel : char { Safe, Warning, Danger, Critical };

inline bool isLand(CellType t)
{
    return t == CellType::Road || t == CellType::House || t == CellType::School ||
           t == CellType::Hospital || t == CellType::Shelter;
}

constexpr double INF_DIST = 1e18;
constexpr double UNREACHABLE_D = 30.0;

struct PopGroup
{
    int adults = 0, children = 0, elderly = 0, vulnerable = 0;
    int total() const
    {
        return adults + children + elderly + vulnerable;
    }
    double vulnIndex() const
    {
        int t = total();
        if (t == 0) return 0;
        double v = 10.0 * (children + 1.5 * elderly + 2.5 * vulnerable) / t;
        return v > 10.0 ? 10.0 : v;
    }
};

struct Edge
{
    int to = 0;
    double baseCost = 1;
    double cost = 1;
    bool blocked = false;
};

struct Node
{
    int id = 0, x = 0, y = 0;
    CellType type = CellType::Empty;
    double elev = 0;
    int code = 0;
};

inline unsigned hash2(int x, int y, int seed)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)seed * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}
struct Rng
{
    unsigned s = 12345;
    unsigned next()
    {
        s = s * 1664525u + 1013904223u;
        return s;
    }
    double uni()
    {
        return (next() >> 8) / 16777216.0;
    }
    int range(int n)
    {
        return (int)((next() >> 8) % (unsigned)n);
    }
};


class Graph
{
public:
    int W = 0, H = 0;
    DynArray<Node> nodes;
    DynArray<DynArray<Edge>> adj;

    void build(const DynArray<char>& cells, const DynArray<double>& elev, int w, int h);
    int idx(int x, int y) const
    {
        return y * W + x;
    }
    bool inBounds(int x, int y) const
    {
        return x >= 0 && y >= 0 && x < W && y < H;
    }

    void updateEdges(const DynArray<char>& passable, const DynArray<double>& depth);
    int edgeCount() const;
    double edgeCost(int a, int b) const;
    std::string label(int id) const;
};


constexpr int MAP_W = 32;
constexpr int MAP_H = 16;

struct ScenarioDef
{
    std::string name, description;
    double baseElev;
    double slope;
    double noise;
    double shelterBonus;
    double startLevel;
    double riseRate;
    int boats;
    int seed;
    int houseDensity;
};

class ScenarioFactory
{
public:
    static int count()
    {
        return 4;
    }
    static const ScenarioDef& def(int i);
    static void buildMap(int i, DynArray<char>& cells, DynArray<double>& elev, int& W, int& H);
};


class FloodEngine
{
public:
    double level = 0;
    double rate = 0.04;
    double speedMult = 1.0;
    int rainTicks = 0;
    double rainBoost = 0.05;

    void init(const ScenarioDef& s)
    {
        level = s.startLevel;
        rate = s.riseRate;
        rainTicks = 0;
    }

    void tick(double intensity, double drainage)
    {
        double r = rate * speedMult * intensity * (1.0 - 0.5 * drainage);
        if (rainTicks > 0)
        {
            r += rainBoost * speedMult;
            --rainTicks;
        }
        level += r;
    }
    double forecastMargin(double intensity) const
    {
        return rate * speedMult * intensity * 15.0;
    }
    double depthAt(double elev) const
    {
        return level > elev ? level - elev : 0.0;
    }
};

class Population
{
public:
    DynArray<PopGroup> groups;
    DynArray<int> evacOrigin;
    FenwickTree remainBIT, evacBIT;
    int initialTotal = 0;

    void generate(const Graph& g, const ScenarioDef& s);
    int total(int node) const
    {
        return groups[node].total();
    }
    PopGroup take(int node, int n);
    void addDisplaced(int node, int n);
    void recordEvacuated(int origin, int n);
    void rebuildBITs();

    long long remaining() const
    {
        return remainBIT.total();
    }
    long long evacuated() const
    {
        return evacBIT.total();
    }
    long long remainingInRows(const Graph& g, int r1, int r2) const;
    long long evacuatedInRows(const Graph& g, int r1, int r2) const;
};


struct ShelterInfo
{
    int node = 0;
    int baseCapacity = 0, capacity = 0;
    int occupancy = 0;
    int reserved = 0;
    bool floodClosed = false;
    int closedUntil = 0;
    int fullUntil = 0;
};

class ShelterSystem
{
public:
    DynArray<ShelterInfo> list;
    DynArray<int> indexOfNode;
    BST<int, int> locationBST;
    BST<long long, int> freeBST;

    void init(const Graph& g, int totalPop, int seed);
    void applyCapacityFactor(double f);
    int freeCapacity(int si, int tick) const;
    bool usable(int si, int tick) const
    {
        return freeCapacity(si, tick) > 0;
    }
    bool openNow(int si, int tick) const;
    int closeByFlood(int si);
    void rebuildFreeIndex(int tick);
    int bestFit(int need, int tick) const;
};


enum class EventType { HeavyRain, RoadFlood, ShelterClosure, ShelterFull, TrappedPopulation, BoatDeployed };

const char* eventName(EventType t);

class EventLog
{
    enum { CAP = 64 };
    std::string text_[CAP];
    int tick_[CAP];
    int head_ = 0, count_ = 0;
    std::vector<std::pair<int, std::string> > all_;
public:
    void clear()
    {
        head_ = count_ = 0;
        all_.clear();
    }
    const std::vector<std::pair<int, std::string> >& all() const
    {
        return all_;
    }
    void add(int tick, const std::string& msg)
    {
        all_.push_back(std::make_pair(tick, msg));
        int pos = (head_ + count_) % CAP;
        if (count_ < CAP) ++count_;
        else head_ = (head_ + 1) % CAP;
        text_[pos] = msg;
        tick_[pos] = tick;
    }
    int size() const
    {
        return count_;
    }
    std::string line(int i) const
    {
        int pos = (head_ + i) % CAP;
        char buf[16];
        snprintf(buf, sizeof buf, "[t%03d] ", tick_[pos]);
        return buf + text_[pos];
    }
};


struct Stats
{
    int tick = 0;
    double level = 0;
    long long initial = 0, remaining = 0, inTransit = 0, inShelters = 0, evacuated = 0, trapped = 0;
    int blockedRoads = 0, activeShelters = 0, totalShelters = 0;
    int regions = 0, isolatedGroups = 0, boatsBusy = 0, boatsTotal = 0;
};

class Statistics
{
public:
    Stats cur;
    DynArray<long long> series;

    void reset()
    {
        cur = Stats();
        series.clear();
    }
    void recordTick(long long evacuated)
    {
        series.push(evacuated);
    }
    void truncate(int n)
    {
        if (series.size() > n) series.resize(n, 0);
    }
    std::string sparkline(int width) const;
};
