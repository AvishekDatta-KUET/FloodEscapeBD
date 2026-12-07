#pragma once
#include "world.h"
#include <string>
#include <vector>


struct Token
{
    char kind = 'n';
    double num = 0;
    char op = 0;
    char var = 0;
    std::string str() const;
};

class RiskEngine
{
    std::string infix_;
    DynArray<Token> postfix_, prefix_;
    bool valid_ = false;

    static bool tokenize(const std::string& s, DynArray<Token>& out, std::string& err);
    static bool convert(const DynArray<Token>& in, DynArray<Token>& out, bool prefixMode, std::string& err);
    static double varValue(char v, double W, double P, double V, double D);
public:
    RiskEngine()
    {
        std::string e;
        setFormula("4*W + 0.02*P + 0.2*V + 0.1*D", e);
    }
    bool setFormula(const std::string& infix, std::string& err);

    double evaluate(double W, double P, double V, double D) const;
    double evaluatePrefix(double W, double P, double V, double D) const;
    RiskLevel classify(double r) const;

    const std::string& infix() const
    {
        return infix_;
    }
    std::string postfixString() const;
    std::string prefixString() const;
    bool valid() const
    {
        return valid_;
    }
};


struct DistEntry
{
    double d;
    int node;
};
struct MinDist
{
    bool operator()(const DistEntry& a, const DistEntry& b) const
    {
        return a.d < b.d;
    }
};

struct RouteResult
{
    bool found = false;
    int target = -1;
    int hops = 0;
    double cost = 0;
    int visited = 0;
    SinglyLinkedList<int> path;
    DynArray<int> order;
};

class RouteEngine
{
    static void finish(const Graph& g, const DynArray<int>& par, int target, RouteResult& r);
public:
    int lastSettled = 0;

    void buildSafetyField(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal,
                          DynArray<double>& dist, DynArray<int>& nextHop, DynArray<int>& dest);
    SinglyLinkedList<int> pathFromField(int from, const DynArray<int>& nextHop) const;

    RouteResult bfs(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const;
    RouteResult dijkstra(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const;
    RouteResult dfsBacktrack(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const;

    int labelRegions(const Graph& g, const DynArray<char>& pass, DynArray<int>& comp) const;
};


struct RiskEntry
{
    int node;
    double risk;
    int pop;
    double key;
    RiskEntry(int n = 0, double r = 0, int p = 0, double k = -1e18) : node(n), risk(r), pop(p), key(k < -1e17 ? r : k) {}
};
struct HigherRisk
{
    bool operator()(const RiskEntry& a, const RiskEntry& b) const
    {
        return a.key > b.key;
    }
};

class PriorityEngine
{
    Heap<RiskEntry, HigherRisk> heap_;
public:
    void rebuild(const DynArray<RiskEntry>& entries);
    bool empty() const
    {
        return heap_.empty();
    }
    int size() const
    {
        return heap_.size();
    }
    RiskEntry pop()
    {
        return heap_.pop();
    }
    DynArray<RiskEntry> topN(int n) const;
    const Heap<RiskEntry, HigherRisk>& heap() const
    {
        return heap_;
    }

    SortStats rankAuto(DynArray<RiskEntry>& v, std::string& usedName) const;
    std::vector<std::string> compareSorts(const DynArray<RiskEntry>& v) const;
};


constexpr int BOAT_SPEED = 3;
constexpr int BOAT_CAPACITY = 10;

struct Boat
{
    int id = 0;
    int busyUntil = 0;
    int departTick = 0, legTicks = 0;
    int load = 0, origin = -1, dest = -1;
    DynArray<int> route;
    int cellAt(int tick) const;
};

struct Convoy
{
    int origin = 0, shelter = 0, count = 0, arriveTick = 0;
    bool byBoat = false;
};
struct EarlierArrival
{
    bool operator()(const Convoy& a, const Convoy& b) const
    {
        return a.arriveTick < b.arriveTick;
    }
};

class RescueSystem
{
public:
    CircularLinkedList<Boat> ring;
    Heap<Convoy, EarlierArrival> convoys;
    int nextBoatId = 1;

    void init(int boats);
    void addBoat();
    Boat* acquireIdleBoat(int tick);
    int busyCount(int tick);


    static bool waterRoute(const Graph& g, const DynArray<double>& depth, const DynArray<char>& goal,
                           int from, DynArray<int>& route);

    DynArray<Boat> exportBoats();
    void importBoats(const DynArray<Boat>& b);
    DynArray<Convoy> exportConvoys() const;
    void importConvoys(const DynArray<Convoy>& c);
};



class OperationPlanner
{
public:
    static const int N = 9;
    int act[N];
    DynArray<int> order;
    OperationPlanner()
    {
        reset();
    }
    void reset();
    bool computeOrder();
    void schedule(int tick);
    bool isActive(int op, int tick) const
    {
        return act[op] >= 0 && act[op] <= tick;
    }
    static const char* name(int op);
    static int depCount();
    static void dep(int k, int& from, int& to);
};
