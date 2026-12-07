#pragma once
#include "algorithms.h"
#include <string>
#include <vector>


struct Params
{
    double floodIntensity = 1.0;
    double drainage = 0.0;
    double capacityFactor = 1.0;
    double roadBlockDepth = 0.5;
    double eventRate = 1.0;
};

struct EvacTask
{
    int node = 0;
    int count = 0;
};

struct Snapshot
{
    int tick = 0, rainTicks = 0, nextBoatId = 1;
    double level = 0;
    bool warned = false, finished = false;
    unsigned rng = 0;
    Params params;
    DynArray<PopGroup> groups;
    DynArray<int> evacOrigin, evUntil, opAct;
    DynArray<ShelterInfo> shelters;
    DynArray<Boat> boats;
    DynArray<Convoy> convoys;
    DynArray<char> sandbag;
    int sandbagsLeft = 0;
};

class Simulation
{
    typedef DoublyLinkedList<Snapshot> History;
    static const int HISTORY_LIMIT = 80;

    void applyEvent(EventType t);
    void randomEvents();
    void processArrivals();
    void recompute();
    void refreshField();
    void runOperations();
    void processEvacuation();
    void processRescue();
    void updateStats();
    void checkFinished();
    void saveSnapshot();
    void restore(const Snapshot& s);
public:
    Graph graph;
    ScenarioDef scen;
    FloodEngine flood;
    Population pop;
    RiskEngine risk;
    RouteEngine route;
    PriorityEngine prio;
    ShelterSystem shelters;
    RescueSystem rescue;
    OperationPlanner ops;
    Statistics stats;
    EventLog elog;
    Params params;
    Stack<Params> paramHistory;
    History history;
    History::Node* cursor = nullptr;
    Queue<EvacTask> evacQueue;
    Rng rng;

    DynArray<double> depth, dist, riskVal;
    DynArray<char> pass, goal;
    DynArray<int> comp, nextHop, dest, evUntil;
    DynArray<RiskLevel> riskLevel;
    DynArray<char> regionHasGoal;
    DynArray<RiskEntry> topList;
    DynArray<RiskEntry> trappedList;
    SinglyLinkedList<int> currentRoute;
    std::string routeInfo;


    static const int SANDBAG_BUDGET = 5;
    DynArray<char> sandbag;
    int sandbagsLeft = SANDBAG_BUDGET;
    DynArray<int> pins;
    DynArray<double> blockIn;
    DynArray<double> slack;
    int cutOffGroups = 0, urgentGroups = 0, urgentNode = -1;
    long long cutOffPeople = 0, urgentPeople = 0, freeSpaceTotal = 0, atRiskPeople = 0;
    double urgentSlack = 99;
    int sugX = -1, sugY = -1;
    long long sugPeople = 0;
    double sugT = 0;


    int scenarioIndex = 0, tick = 0;
    bool warned = false, finished = false;
    int regionCount = 0, isolatedGroups = 0;
    int lastQueued = 0, lastProcessed = 0, lastSettled = 0;
    std::string lastSortName = "-";
    SortStats lastSort;

    Simulation();
    void loadScenario(int i);
    void reset()
    {
        loadScenario(scenarioIndex);
    }
    void step();
    bool stepBack();
    bool stepForward();

    void triggerEvent(EventType t);
    std::string setParam(const std::string& name, double v);
    std::string undoParam();
    bool setFormula(const std::string& infix, std::string& msg);
    std::string findLocation(int code);

    int hottestNode() const
    {
        return topList.size() ? topList[0].node : -1;
    }
    RouteResult runRoute(int alg, int from);
    std::vector<std::string> compareRoutes(int from);
    std::string label(int id) const
    {
        return graph.label(id);
    }

    double elevOf(int i) const
    {
        return graph.nodes[i].elev + (sandbag[i] ? 0.5 : 0.0);
    }
    double riseNow() const;
    bool isPinned(int node) const
    {
        for (int i = 0; i < pins.size(); ++i) if (pins[i] == node) return true;
        return false;
    }
    std::string placeSandbag(int x, int y);
    std::string autoSandbag();
    std::string pinLocation(int code);
    void clearPins();
    std::vector<std::string> advice();

    struct ScoreCard
    {
        long long initial = 0, inShelters = 0, safeLand = 0, danger = 0;
        int score = 0, tick = 0;
        std::string grade;
    };
    ScoreCard scoreCard();
};
