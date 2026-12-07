#include "simulation.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

static const int WALK_GROUP = 14;
static const double WALK_SPEED = 3.0;
static const double BUILDING_PASS_DEPTH = 1.2;
static const double MAX_LEVEL = 4.0;
static const int MAX_TICKS = 500;

static std::string fmt1(double v)
{
    char b[32];
    snprintf(b, sizeof b, "%.1f", v);
    return b;
}

Simulation::Simulation()
{
    loadScenario(0);
}

void Simulation::loadScenario(int i)
{
    scenarioIndex = i;
    scen = ScenarioFactory::def(i);
    DynArray<char> cells;
    DynArray<double> elev;
    int W, H;
    ScenarioFactory::buildMap(i, cells, elev, W, H);
    graph.build(cells, elev, W, H);

    params = Params();
    {
        std::string e;
        risk.setFormula("4*W + 0.02*P + 0.2*V + 0.1*D", e);
    }
    while (!paramHistory.empty()) paramHistory.pop();
    flood.init(scen);
    pop.generate(graph, scen);
    shelters.init(graph, pop.initialTotal, scen.seed);
    rescue.init(scen.boats);
    ops.reset();
    stats.reset();
    elog.clear();
    history.clear();
    cursor = nullptr;
    evacQueue.clear();
    evUntil.clear();
    evUntil.resize(W * H, 0);
    sandbag.clear();
    sandbag.resize(W * H, 0);
    sandbagsLeft = SANDBAG_BUDGET;
    pins.clear();
    currentRoute.clear();
    routeInfo.clear();
    tick = 0;
    warned = false;
    finished = false;
    rng.s = (unsigned)scen.seed * 7919u + 1u;
    lastSortName = "-";
    lastSort = SortStats();

    recompute();
    updateStats();
    stats.recordTick(0);
    saveSnapshot();
    elog.add(0, "Scenario loaded: " + scen.name);
}

// ----- main tick ----
void Simulation::step()
{
    if (finished) return;
    if (cursor && cursor != history.tail()) history.truncateAfter(cursor);   // branch from past
    ++tick;
    flood.tick(params.floodIntensity, params.drainage);
    randomEvents();
    processArrivals();
    recompute();
    runOperations();
    processEvacuation();
    processRescue();
    recompute();
    updateStats();
    stats.recordTick(stats.cur.evacuated);
    checkFinished();
    saveSnapshot();
}

void Simulation::recompute()
{
    int n = graph.W * graph.H;
    depth.clear();
    depth.resize(n, 0.0);
    pass.clear();
    pass.resize(n, 0);
    for (int i = 0; i < n; ++i)
    {
        const Node& nd = graph.nodes[i];
        depth[i] = flood.depthAt(elevOf(i));
        if (!isLand(nd.type)) continue;
        double lim = nd.type == CellType::Road ? params.roadBlockDepth : BUILDING_PASS_DEPTH;
        pass[i] = (depth[i] < lim && tick >= evUntil[i]) ? 1 : 0;
    }
    graph.updateEdges(pass, depth);


    for (int si = 0; si < shelters.list.size(); ++si)
    {
        ShelterInfo& s = shelters.list[si];
        if (!s.floodClosed && !pass[s.node])
        {
            int disp = shelters.closeByFlood(si);
            pop.addDisplaced(s.node, disp);
            elog.add(tick, "Shelter " + label(s.node) + " flooded and closed" +
                     (disp ? ": " + std::to_string(disp) + " people displaced" : ""));
        }
    }
    shelters.rebuildFreeIndex(tick);
    refreshField();

    regionCount = route.labelRegions(graph, pass, comp);
    DynArray<char> hasPeople;
    hasPeople.resize(regionCount, 0);
    regionHasGoal.clear();
    regionHasGoal.resize(regionCount, 0);
    isolatedGroups = 0;
    for (int i = 0; i < n; ++i)
    {
        if (comp[i] >= 0)
        {
            if (goal[i]) regionHasGoal[comp[i]] = 1;
            if (pop.total(i) > 0) hasPeople[comp[i]] = 1;
        }
        else if (pop.total(i) > 0 && isLand(graph.nodes[i].type) && !pass[i]) ++isolatedGroups;
    }
    for (int c = 0; c < regionCount; ++c) if (hasPeople[c] && !regionHasGoal[c]) ++isolatedGroups;

    double rise = riseNow();
    blockIn.clear();
    blockIn.resize(n, 999.0);
    for (int i = 0; i < n; ++i)
    {
        if (!isLand(graph.nodes[i].type)) continue;
        double lim = graph.nodes[i].type == CellType::Road ? params.roadBlockDepth : BUILDING_PASS_DEPTH;
        blockIn[i] = pass[i] ? std::max(0.0, (lim + elevOf(i) - flood.level) / rise) : 0.0;
    }
    freeSpaceTotal = 0;
    for (int si = 0; si < shelters.list.size(); ++si) freeSpaceTotal += shelters.freeCapacity(si, tick);

    riskVal.clear();
    riskVal.resize(n, 0.0);
    riskLevel.clear();
    riskLevel.resize(n, RiskLevel::Safe);
    slack.clear();
    slack.resize(n, 99.0);
    DynArray<long long> bott;
    bott.resize(n, 0);
    cutOffGroups = urgentGroups = 0;
    cutOffPeople = urgentPeople = 0;
    atRiskPeople = 0;
    urgentNode = -1;
    urgentSlack = 99;
    DynArray<RiskEntry> entries;
    double margin = flood.forecastMargin(params.floodIntensity);
    for (int i = 0; i < n; ++i)
    {
        const Node& nd = graph.nodes[i];
        if (!isLand(nd.type)) continue;
        double W = std::max(0.0, flood.level + margin - elevOf(i));
        int P = pop.total(i);
        double V = pop.groups[i].vulnIndex();
        double D = dist[i] < INF_DIST ? dist[i] : UNREACHABLE_D;
        double r = risk.evaluate(W, P, V, D);
        riskVal[i] = r;
        riskLevel[i] = risk.classify(r);
        if (P <= 0) continue;
        if (riskLevel[i] != RiskLevel::Safe) atRiskPeople += P;
        if (!(pass[i] && dist[i] < INF_DIST))
        {
            slack[i] = -99;
            ++cutOffGroups;
            cutOffPeople += P;
        }
        else
        {
            double dl = 999;
            int bn = -1;
            for (int v = i; v != -1; v = nextHop[v]) if (blockIn[v] < dl)
                {
                    dl = blockIn[v];
                    bn = v;
                }
            slack[i] = dl - dist[i] / WALK_SPEED;
            if (slack[i] < 8 && bn >= 0 && graph.nodes[bn].type == CellType::Road && !sandbag[bn]) bott[bn] += P;
            if (slack[i] < 6)
            {
                ++urgentGroups;
                urgentPeople += P;
                if (slack[i] < urgentSlack)
                {
                    urgentSlack = slack[i];
                    urgentNode = i;
                }
            }
        }
        double sl = slack[i];
        double bonus = sl < 10 ? (10.0 - std::max(sl, -10.0)) * 0.4 : 0.0;
        entries.push(RiskEntry(i, r, P, r + bonus + (isPinned(i) ? 50.0 : 0.0)));
    }
    sugX = sugY = -1;
    sugPeople = 0;
    sugT = 0;
    for (int i = 0; i < n; ++i)
        if (bott[i] > sugPeople)
        {
            sugPeople = bott[i];
            sugX = graph.nodes[i].x;
            sugY = graph.nodes[i].y;
            sugT = blockIn[i];
        }
    prio.rebuild(entries);
    topList = prio.topN(8);
}

void Simulation::refreshField()
{
    int n = graph.W * graph.H;
    goal.clear();
    goal.resize(n, 0);
    for (int si = 0; si < shelters.list.size(); ++si)
        if (shelters.usable(si, tick) && pass[shelters.list[si].node]) goal[shelters.list[si].node] = 1;
    route.buildSafetyField(graph, pass, goal, dist, nextHop, dest);
    lastSettled = route.lastSettled;
}

void Simulation::runOperations()
{
    if (!warned)
    {
        for (int i = 0; i < topList.size(); ++i)
            if (riskLevel[topList[i].node] != RiskLevel::Safe || slack[topList[i].node] < 6.0)
            {
                warned = true;
                ops.schedule(tick);
                elog.add(tick, "FLOOD WARNING broadcast - operation plan scheduled (topological order)");
                break;
            }
    }
    if (warned)
        for (int op = 1; op < OperationPlanner::N; ++op)
            if (ops.act[op] == tick) elog.add(tick, std::string("Operation started: ") + OperationPlanner::name(op));
}


void Simulation::processEvacuation()
{
    lastQueued = lastProcessed = 0;
    trappedList.clear();
    currentRoute.clear();
    routeInfo.clear();

    while (!prio.empty())
    {
        RiskEntry e = prio.pop();
        if (riskLevel[e.node] == RiskLevel::Safe && slack[e.node] >= 6.0) continue;
        bool reachable = pass[e.node] && dist[e.node] < INF_DIST;
        if (!reachable)
        {
            trappedList.push(e);
            continue;
        }
        CellType t = graph.nodes[e.node].type;
        int op = t == CellType::Hospital ? 4 : t == CellType::School ? 5 : 6;
        if (!ops.isActive(op, tick)) continue;
        EvacTask task;
        task.node = e.node;
        task.count = std::min(e.pop, WALK_GROUP);
        evacQueue.enqueue(task);
        ++lastQueued;
    }

    bool first = true;
    while (!evacQueue.empty())
    {
        EvacTask t = evacQueue.dequeue();
        int sent = 0;
        for (int attempt = 0; attempt < 3 && !sent; ++attempt)
        {
            if (!(pass[t.node] && dist[t.node] < INF_DIST)) break;
            int dst = dest[t.node];
            int si = shelters.indexOfNode[dst];
            int freeCap = shelters.freeCapacity(si, tick);
            if (freeCap <= 0)
            {
                refreshField();
                continue;
            }
            PopGroup g = pop.take(t.node, std::min(t.count, freeCap));
            int n = g.total();
            if (n <= 0) break;
            double cost = dist[t.node];
            int eta = std::max(1, (int)std::ceil(cost / WALK_SPEED));
            SinglyLinkedList<int> path = route.pathFromField(t.node, nextHop);
            shelters.list[si].reserved += n;
            Convoy c;
            c.origin = t.node;
            c.shelter = dst;
            c.count = n;
            c.arriveTick = tick + eta;
            c.byBoat = false;
            rescue.convoys.push(c);
            sent = n;
            ++lastProcessed;
            if (first)
            {
                currentRoute = path;
                first = false;
                routeInfo = label(t.node) + " -> " + label(dst) + "  hops " + std::to_string(path.size() - 1) +
                            "  cost " + fmt1(cost) + "  eta " + std::to_string(eta) + " ticks  (" + std::to_string(n) + " people)";
            }
            if (shelters.freeCapacity(si, tick) == 0)
            {
                elog.add(tick, "Shelter " + label(dst) + " is full - routes recalculated");
                refreshField();
            }
        }
        if (!sent && !(pass[t.node] && dist[t.node] < INF_DIST))
            trappedList.push(RiskEntry{t.node, riskVal[t.node], pop.total(t.node)});
    }
}

void Simulation::processRescue()
{
    if (!(ops.isActive(3, tick) && ops.isActive(7, tick))) return;
    if (trappedList.size() == 0) return;
    lastSort = prio.rankAuto(trappedList, lastSortName);
    for (int k = 0; k < trappedList.size(); ++k)
    {
        int node = trappedList[k].node;
        int people = pop.total(node);
        if (people <= 0) continue;
        DynArray<int> cells;
        if (!RescueSystem::waterRoute(graph, depth, goal, node, cells)) continue;
        int dst = cells[cells.size() - 1];
        int si = shelters.indexOfNode[dst];
        int load = std::min(std::min(people, BOAT_CAPACITY), shelters.freeCapacity(si, tick));
        if (load <= 0) continue;
        Boat* b = rescue.acquireIdleBoat(tick);
        if (!b)
        {
            if (tick % 6 == 0) elog.add(tick, "All rescue boats busy - trapped groups waiting");
            break;
        }
        PopGroup g = pop.take(node, load);
        int n = g.total();
        int leg = std::max(1, (cells.size() + BOAT_SPEED - 1) / BOAT_SPEED);
        b->departTick = tick;
        b->legTicks = leg;
        b->busyUntil = tick + 2 * leg + 1;
        b->load = n;
        b->origin = node;
        b->dest = dst;
        b->route = cells;
        shelters.list[si].reserved += n;
        Convoy c;
        c.origin = node;
        c.shelter = dst;
        c.count = n;
        c.arriveTick = tick + leg;
        c.byBoat = true;
        rescue.convoys.push(c);
        elog.add(tick, "Boat #" + std::to_string(b->id) + " rescues " + std::to_string(n) + " from " +
                 label(node) + " -> " + label(dst));
        if (shelters.freeCapacity(si, tick) == 0) refreshField();
    }
}

void Simulation::processArrivals()
{
    while (!rescue.convoys.empty() && rescue.convoys.top().arriveTick <= tick)
    {
        Convoy c = rescue.convoys.pop();
        int si = shelters.indexOfNode[c.shelter];
        ShelterInfo& s = shelters.list[si];
        s.reserved = std::max(0, s.reserved - c.count);
        if (!s.floodClosed)
        {
            s.occupancy += c.count;
            pop.recordEvacuated(c.origin, c.count);
        }
        else
        {
            pop.addDisplaced(c.shelter, c.count);
            elog.add(tick, std::to_string(c.count) + " people reached a flooded shelter - stranded");
        }
    }
}


void Simulation::randomEvents()
{
    if (tick < 3) return;
    if (rng.uni() >= 0.07 * params.eventRate) return;
    int r = rng.range(100);
    EventType t = r < 30 ? EventType::HeavyRain : r < 55 ? EventType::RoadFlood :
                  r < 67 ? EventType::ShelterClosure : r < 80 ? EventType::ShelterFull :
                  r < 90 ? EventType::TrappedPopulation : EventType::BoatDeployed;
    applyEvent(t);
}

void Simulation::applyEvent(EventType t)
{
    int n = graph.W * graph.H;
    switch (t)
    {
    case EventType::HeavyRain:
        flood.rainTicks = 6;
        elog.add(tick, "EVENT heavy rainfall: water rising faster for 6 ticks");
        break;
    case EventType::RoadFlood:
        for (int tries = 0; tries < 80; ++tries)
        {
            int i = rng.range(n);
            if (graph.nodes[i].type == CellType::Road && tick >= evUntil[i])
            {
                evUntil[i] = tick + 18;
                elog.add(tick, "EVENT road washed out at " + label(i));
                break;
            }
        }
        break;
    case EventType::ShelterClosure:
        if (shelters.list.size())
        {
            int si = rng.range(shelters.list.size());
            shelters.list[si].closedUntil = tick + 15;
            elog.add(tick, "EVENT shelter " + label(shelters.list[si].node) + " closed for inspection (15 ticks)");
        }
        break;
    case EventType::ShelterFull:
        if (shelters.list.size())
        {
            int si = rng.range(shelters.list.size());
            shelters.list[si].fullUntil = tick + 12;
            elog.add(tick, "EVENT shelter " + label(shelters.list[si].node) + " declared FULL (12 ticks)");
        }
        break;
    case EventType::TrappedPopulation:
        for (int tries = 0; tries < 80; ++tries)
        {
            int i = rng.range(n);
            CellType ty = graph.nodes[i].type;
            if ((ty == CellType::House || ty == CellType::School) && pop.total(i) > 0 && pass[i])
            {
                for (int k = 0; k < graph.adj[i].size(); ++k) evUntil[graph.adj[i][k].to] = tick + 20;
                elog.add(tick, "EVENT population trapped at " + label(i) + ": access roads cut");
                break;
            }
        }
        break;
    case EventType::BoatDeployed:
        rescue.addBoat();
        elog.add(tick, "EVENT extra rescue boat deployed (#" + std::to_string(rescue.nextBoatId - 1) + ")");
        break;
    }
}

void Simulation::triggerEvent(EventType t)
{
    applyEvent(t);
    recompute();
    updateStats();
}

void Simulation::updateStats()
{
    Stats& s = stats.cur;
    int n = graph.W * graph.H;
    s.tick = tick;
    s.level = flood.level;
    s.initial = pop.initialTotal;
    s.remaining = pop.remaining();
    s.evacuated = pop.evacuated();
    s.inTransit = 0;
    for (int i = 0; i < rescue.convoys.size(); ++i) s.inTransit += rescue.convoys.at(i).count;
    s.inShelters = 0;
    s.activeShelters = 0;
    s.totalShelters = shelters.list.size();
    for (int si = 0; si < shelters.list.size(); ++si)
    {
        s.inShelters += shelters.list[si].occupancy;
        if (shelters.openNow(si, tick)) ++s.activeShelters;
    }
    s.trapped = 0;
    s.blockedRoads = 0;
    for (int i = 0; i < n; ++i)
    {
        if (pop.total(i) > 0 && !(pass[i] && dist[i] < INF_DIST)) s.trapped += pop.total(i);
        if (graph.nodes[i].type == CellType::Road && !pass[i]) ++s.blockedRoads;
    }
    s.regions = regionCount;
    s.isolatedGroups = isolatedGroups;
    s.boatsTotal = rescue.ring.size();
    s.boatsBusy = rescue.busyCount(tick);
}

void Simulation::checkFinished()
{
    long long exposed = 0;
    for (int i = 0; i < graph.W * graph.H; ++i)
        if (pop.total(i) > 0 && elevOf(i) <= MAX_LEVEL) exposed += pop.total(i);
    if (exposed == 0 && rescue.convoys.empty())
    {
        finished = true;
        elog.add(tick, "MISSION COMPLETE: everyone at risk is safe in a shelter");
    }
    else if (flood.level >= MAX_LEVEL || tick >= MAX_TICKS)
    {
        finished = true;
        elog.add(tick, exposed == 0 ? std::string("Flood peak reached: all evacuees are safe in shelters")
                 : "Flood peak reached: " + std::to_string(exposed) + " people were still exposed");
    }
}


void Simulation::saveSnapshot()
{
    Snapshot s;
    s.tick = tick;
    s.level = flood.level;
    s.rainTicks = flood.rainTicks;
    s.warned = warned;
    s.finished = finished;
    s.rng = rng.s;
    s.nextBoatId = rescue.nextBoatId;
    s.params = params;
    s.groups = pop.groups;
    s.evacOrigin = pop.evacOrigin;
    s.evUntil = evUntil;
    s.shelters = shelters.list;
    s.sandbag = sandbag;
    s.sandbagsLeft = sandbagsLeft;
    s.boats = rescue.exportBoats();
    s.convoys = rescue.exportConvoys();
    for (int i = 0; i < OperationPlanner::N; ++i) s.opAct.push(ops.act[i]);
    cursor = history.pushBack(s);
    while (history.size() > HISTORY_LIMIT && history.head() != cursor) history.popFront();
}

void Simulation::restore(const Snapshot& s)
{
    tick = s.tick;
    flood.level = s.level;
    flood.rainTicks = s.rainTicks;
    warned = s.warned;
    finished = s.finished;
    rng.s = s.rng;
    rescue.nextBoatId = s.nextBoatId;
    params = s.params;
    pop.groups = s.groups;
    pop.evacOrigin = s.evacOrigin;
    pop.rebuildBITs();
    evUntil = s.evUntil;
    sandbag = s.sandbag;
    sandbagsLeft = s.sandbagsLeft;
    shelters.list = s.shelters;
    shelters.applyCapacityFactor(params.capacityFactor);
    rescue.importBoats(s.boats);
    rescue.importConvoys(s.convoys);
    for (int i = 0; i < OperationPlanner::N; ++i) ops.act[i] = s.opAct[i];
    stats.truncate(tick + 1);
    evacQueue.clear();
    recompute();
    updateStats();
}

bool Simulation::stepBack()
{
    if (!cursor || !cursor->prev) return false;
    cursor = cursor->prev;
    restore(cursor->val);
    elog.add(tick, "<< rewound to tick " + std::to_string(tick));
    return true;
}
bool Simulation::stepForward()
{
    if (!cursor || !cursor->next) return false;
    cursor = cursor->next;
    restore(cursor->val);
    elog.add(tick, ">> forward to tick " + std::to_string(tick));
    return true;
}


std::string Simulation::setParam(const std::string& name, double v)
{
    Params old = params;
    Params p = params;
    if (name == "intensity")      p.floodIntensity = std::max(0.2, std::min(4.0, v));
    else if (name == "drainage")  p.drainage = std::max(0.0, std::min(0.8, v));
    else if (name == "capacity")  p.capacityFactor = std::max(0.2, std::min(2.0, v));
    else if (name == "blockdepth")p.roadBlockDepth = std::max(0.1, std::min(1.0, v));
    else if (name == "events")    p.eventRate = std::max(0.0, std::min(4.0, v));
    else return "unknown parameter (intensity, drainage, capacity, blockdepth, events)";
    paramHistory.push(old);
    params = p;
    shelters.applyCapacityFactor(params.capacityFactor);
    recompute();
    updateStats();
    elog.add(tick, "WHAT-IF " + name + " = " + fmt1(v));
    return "ok";
}

std::string Simulation::undoParam()
{
    if (paramHistory.empty()) return "nothing to undo";
    params = paramHistory.pop();
    shelters.applyCapacityFactor(params.capacityFactor);
    recompute();
    updateStats();
    elog.add(tick, "WHAT-IF change undone (stack pop)");
    return "ok";
}

bool Simulation::setFormula(const std::string& infix, std::string& msg)
{
    if (!risk.setFormula(infix, msg)) return false;
    recompute();
    updateStats();
    elog.add(tick, "Risk formula changed: " + risk.infix());
    msg = "ok";
    return true;
}

std::string Simulation::findLocation(int code)
{
    DynArray<int> trace;
    BST<int, int>::Node* nd = shelters.locationBST.find(code, &trace);
    std::string path;
    for (int i = 0; i < trace.size(); ++i) path += std::to_string(trace[i]) + (i + 1 < trace.size() ? " > " : "");
    if (!nd) return "code " + std::to_string(code) + " not found. BST path: " + path;
    const Node& n = graph.nodes[nd->val];
    return label(nd->val) + " at (" + std::to_string(n.x) + "," + std::to_string(n.y) + ") people " +
           std::to_string(pop.total(nd->val)) + " depth " + fmt1(depth[nd->val]) + "m risk " + fmt1(riskVal[nd->val]) +
           " | BST path (" + std::to_string(trace.size()) + " steps, height " +
           std::to_string(shelters.locationBST.height()) + "): " + path;
}

RouteResult Simulation::runRoute(int alg, int from)
{
    if (alg == 0) return route.bfs(graph, pass, goal, from);
    if (alg == 1) return route.dijkstra(graph, pass, goal, from);
    return route.dfsBacktrack(graph, pass, goal, from);
}

std::vector<std::string> Simulation::compareRoutes(int from)
{
    std::vector<std::string> out;
    if (from < 0)
    {
        out.push_back("No populated zone to route from.");
        return out;
    }
    static const char* names[3] = {"BFS (queue)", "Dijkstra (heap)", "DFS (stack)"};
    char buf[200];
    snprintf(buf, sizeof buf, "Routing from %s to nearest free shelter:", label(from).c_str());
    out.push_back(buf);
    for (int a = 0; a < 3; ++a)
    {
        long long before = g_ops.bfs + g_ops.dijkstra + g_ops.dfs;
        RouteResult r = runRoute(a, from);
        long long ops_ = g_ops.bfs + g_ops.dijkstra + g_ops.dfs - before;
        if (r.found)
            snprintf(buf, sizeof buf, "  %-16s visited %-4d hops %-3d cost %-6.1f ops %lld", names[a], r.visited, r.hops, r.cost, ops_);
        else
            snprintf(buf, sizeof buf, "  %-16s visited %-4d NO ROUTE (blocked / no free shelter)", names[a], r.visited);
        out.push_back(buf);
    }
    out.push_back("  BFS = fewest roads; Dijkstra = cheapest (flood-aware); DFS = any path.");
    return out;
}


double Simulation::riseNow() const
{
    double r = flood.rate * flood.speedMult * params.floodIntensity * (1.0 - 0.5 * params.drainage);
    return r < 1e-6 ? 1e-6 : r;
}


std::string Simulation::placeSandbag(int x, int y)
{
    if (finished) return "the mission is over";
    if (!graph.inBounds(x, y)) return "outside the map (x 0.." + std::to_string(graph.W - 1) + ", y 0.." + std::to_string(graph.H - 1) + ")";
    int id = graph.idx(x, y);
    if (graph.nodes[id].type != CellType::Road) return "sandbags can only protect ROAD cells";
    if (sandbagsLeft <= 0) return "no sandbag teams left";
    static const int dx[5] = {0, 1, -1, 0, 0}, dy[5] = {0, 0, 0, 1, -1};
    int made = 0;
    for (int k = 0; k < 5; ++k)
    {
        int nx = x + dx[k], ny = y + dy[k];
        if (!graph.inBounds(nx, ny)) continue;
        int v = graph.idx(nx, ny);
        if (graph.nodes[v].type == CellType::Road && !sandbag[v])
        {
            sandbag[v] = 1;
            ++made;
        }
    }
    if (!made) return "that spot is already protected";
    --sandbagsLeft;
    elog.add(tick, "Sandbag wall built at (" + std::to_string(x) + "," + std::to_string(y) + ") - " + std::to_string(sandbagsLeft) + " teams left");
    recompute();
    updateStats();
    return "ok";
}

std::string Simulation::autoSandbag()
{
    if (sugX < 0) return "no road is worth protecting right now";
    return placeSandbag(sugX, sugY);
}

std::string Simulation::pinLocation(int code)
{
    BST<int, int>::Node* nd = shelters.locationBST.find(code);
    if (!nd) return "unknown location code " + std::to_string(code);
    if (!isPinned(nd->val)) pins.push(nd->val);
    elog.add(tick, "Commander PINNED " + label(nd->val) + " as top evacuation priority");
    recompute();
    updateStats();
    return "ok";
}

void Simulation::clearPins()
{
    pins.clear();
    elog.add(tick, "All pinned priorities cleared");
    recompute();
    updateStats();
}

std::vector<std::string> Simulation::advice()
{
    std::vector<std::string> a;
    char b[220];
    double rise = riseNow();
    if (finished)
    {
        a.push_back("+ Mission over. Type 'report' to save the report card or 'menu' for a new mission.");
    }
    else
    {
        if (cutOffPeople > 0)
        {
            snprintf(b, sizeof b, "! %lld people (%d groups) are CUT OFF by water. Boats are their only way out (idle %d/%d).",
                     cutOffPeople, cutOffGroups, rescue.ring.size() - rescue.busyCount(tick), rescue.ring.size());
            a.push_back(b);
        }
        if (urgentPeople > 0 && urgentNode >= 0)
        {
            snprintf(b, sizeof b, "* %lld people (%d groups) must leave within 6 ticks. Most urgent: %s with %.0f ticks to spare.",
                     urgentPeople, urgentGroups, label(urgentNode).c_str(), std::max(0.0, urgentSlack));
            a.push_back(b);
        }
        if (atRiskPeople > freeSpaceTotal)
        {
            snprintf(b, sizeof b, "! Shelter space is short by %lld places. Try:  whatif capacity 1.5", atRiskPeople - freeSpaceTotal);
            a.push_back(b);
        }
        if (sugX >= 0 && sandbagsLeft > 0)
        {
            snprintf(b, sizeof b, "i Tip: 'sandbag auto' protects the road at (%d,%d) used by %lld people; it floods in ~%.0f ticks.",
                     sugX, sugY, sugPeople, sugT);
            a.push_back(b);
        }
        if (a.empty()) a.push_back("+ Situation under control. Press Enter to advance one tick, or type 'start'.");
    }
    snprintf(b, sizeof b, "i Forecast: %.2f m now, ~%.2f m in 10 ticks, ~%.2f m in 20 (rising %.3f m/tick). Peak limit %.1f m.",
             flood.level, flood.level + 10 * rise, flood.level + 20 * rise, rise, MAX_LEVEL);
    a.push_back(b);
    return a;
}


Simulation::ScoreCard Simulation::scoreCard()
{
    ScoreCard c;
    c.initial = pop.initialTotal;
    c.tick = tick;
    c.inShelters = stats.cur.inShelters + stats.cur.inTransit;
    for (int i = 0; i < graph.W * graph.H; ++i)
    {
        int p = pop.total(i);
        if (p <= 0) continue;
        if (depth[i] < 0.3 && pass[i]) c.safeLand += p;
        else c.danger += p;
    }
    double saved = c.initial > 0 ? double(c.inShelters + c.safeLand) / c.initial : 1.0;
    if (saved > 1) saved = 1;
    double speed = std::max(0.0, 1.0 - tick / 150.0);
    c.score = (int)(900 * saved + 100 * speed * saved + 0.5);
    c.grade = c.score >= 950 ? "S" : c.score >= 880 ? "A" : c.score >= 780 ? "B" : c.score >= 650 ? "C" : c.score >= 500 ? "D" : "F";
    return c;
}
