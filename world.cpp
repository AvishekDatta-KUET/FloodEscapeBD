#include "world.h"
#include <algorithm>
#include <cmath>

OpCounters g_ops;

void Graph::build(const DynArray<char>& cells, const DynArray<double>& elev, int w, int h)
{
    W = w;
    H = h;
    nodes.clear();
    adj.clear();
    int cnt[4] = {0, 0, 0, 0};

    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            Node n;
            n.id = y * W + x;
            n.x = x;
            n.y = y;
            n.elev = elev[n.id];
            switch (cells[n.id])
            {
            case '~':
                n.type = CellType::River;
                break;
            case '=':
                n.type = CellType::Road;
                break;
            case 'h':
                n.type = CellType::House;
                n.code = 1000 + cnt[0]++;
                break;
            case 'S':
                n.type = CellType::School;
                n.code = 2000 + cnt[1]++;
                break;
            case 'M':
                n.type = CellType::Hospital;
                n.code = 3000 + cnt[2]++;
                break;
            case 'A':
                n.type = CellType::Shelter;
                n.code = 4000 + cnt[3]++;
                break;
            default:
                n.type = CellType::Empty;
                break;
            }
            nodes.push(n);
        }

    adj.resize(W * H, DynArray<Edge>());


    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            int a = idx(x, y);
            if (!isLand(nodes[a].type)) continue;
            for (int dir = 0; dir < 2; ++dir)
            {
                int nx = x + (dir == 0), ny = y + (dir == 1);
                if (!inBounds(nx, ny)) continue;
                int b = idx(nx, ny);
                if (!isLand(nodes[b].type)) continue;
                if (nodes[a].type != CellType::Road && nodes[b].type != CellType::Road) continue;
                double c = 1.0 + (hash2(x, y, 7 + dir) % 2);
                adj[a].push(Edge{b, c, c, false});
                adj[b].push(Edge{a, c, c, false});
            }
        }
}

void Graph::updateEdges(const DynArray<char>& passable, const DynArray<double>& depth)
{
    for (int a = 0; a < W * H; ++a)
        for (int k = 0; k < adj[a].size(); ++k)
        {
            Edge& e = adj[a][k];
            e.blocked = !passable[a] || !passable[e.to];
            double d = depth[a] > depth[e.to] ? depth[a] : depth[e.to];
            e.cost = e.baseCost * (1.0 + 1.5 * d);
        }
}

int Graph::edgeCount() const
{
    int c = 0;
    for (int a = 0; a < W * H; ++a) c += adj[a].size();
    return c / 2;
}

double Graph::edgeCost(int a, int b) const
{
    for (int k = 0; k < adj[a].size(); ++k)
        if (adj[a][k].to == b) return adj[a][k].cost;
    return 0;
}

std::string Graph::label(int id) const
{
    const Node& n = nodes[id];
    if (n.code > 0)
    {
        char c = n.type == CellType::House ? 'H' : n.type == CellType::School ? 'S'
                 : n.type == CellType::Hospital ? 'M' : 'A';
        return std::string(1, c) + std::to_string(n.code);
    }
    return "(" + std::to_string(n.x) + "," + std::to_string(n.y) + ")";
}

static const ScenarioDef kDefs[4] =
{
    {
        "Rural Riverine Village",
        "",
        0.30, 0.26, 0.15, 1.6, 0.20, 0.040, 2, 11, 55
    },
    {
        "Haor Region ",
        "",
        0.45, 0.07, 0.12, 1.7, 0.25, 0.030, 3, 23, 45
    },
    {
        "Coastal Area (cyclone surge)",
        "",
        0.30, 0.28, 0.10, 2.8, 0.20, 0.070, 2, 37, 60
    },
    {
        "Urban Flooding (waterlogging)",
        "",
        0.50, 0.00, 1.60, 3.2, 0.30, 0.050, 2, 51, 75
    },
};

const ScenarioDef& ScenarioFactory::def(int i)
{
    return kDefs[i];
}

void ScenarioFactory::buildMap(int sc, DynArray<char>& cells, DynArray<double>& elev, int& W, int& H)
{
    W = MAP_W;
    H = MAP_H;
    const ScenarioDef& d = kDefs[sc];
    cells.clear();
    cells.resize(W * H, '.');

    auto inb = [&](int x, int y)
    {
        return x >= 0 && y >= 0 && x < W && y < H;
    };
    auto get = [&](int x, int y)
    {
        return cells[y * W + x];
    };
    auto put = [&](int x, int y, char c)
    {
        if (inb(x, y)) cells[y * W + x] = c;
    };
    auto hline = [&](int y, int x0, int x1)
    {
        for (int x = x0; x <= x1; ++x) put(x, y, '=');
    };
    auto vline = [&](int x, int y0, int y1)
    {
        for (int y = y0; y <= y1; ++y) put(x, y, '=');
    };
    auto rect = [&](int x0, int y0, int x1, int y1, char c)
    {
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) put(x, y, c);
    };
    auto near = [&](char t, int x, int y)
    {
        static const int dx[4] = {0, 0, -1, 1}, dy[4] = {-1, 1, 0, 0};
        for (int k = 0; k < 4; ++k)
        {
            int nx = x + dx[k], ny = y + dy[k];
            if (inb(nx, ny) && get(nx, ny) == '.')
            {
                put(nx, ny, t);
                return;
            }
        }
    };

    switch (sc)
    {
    case 0:
        rect(0, 0, 2, H - 1, '~');
        rect(3, 6, 3, 9, '~');
        vline(10, 0, 15);
        vline(22, 0, 15);
        hline(3, 4, 31);
        hline(8, 4, 31);
        hline(13, 4, 31);
        near('A', 25, 3);
        near('A', 28, 8);
        near('A', 14, 13);
        near('A', 10, 1);
        near('S', 10, 5);
        near('S', 22, 5);
        near('M', 22, 10);
        break;
    case 1:
        rect(0, 11, W - 1, H - 1, '~');
        rect(28, 0, 31, 2, '~');
        hline(4, 0, 31);
        hline(9, 0, 31);
        vline(6, 4, 9);
        vline(15, 0, 9);
        vline(26, 4, 9);
        near('A', 20, 4);
        near('A', 10, 9);
        near('A', 29, 9);
        near('A', 15, 1);
        near('S', 6, 6);
        near('S', 26, 6);
        near('M', 15, 6);
        break;
    case 2:
        rect(0, 13, W - 1, H - 1, '~');
        rect(19, 0, 19, 12, '~');
        vline(8, 0, 12);
        vline(27, 0, 12);
        vline(13, 4, 12);
        hline(4, 0, 31);
        hline(9, 0, 31);           // cross the creek = bridges
        near('A', 8, 1);
        near('A', 27, 2);
        near('A', 3, 9);
        near('A', 27, 12);
        near('S', 13, 6);
        near('M', 27, 6);
        break;
    default:
        for (int x :
                {
                    3, 10, 17, 24, 30
                }) vline(x, 0, 15);
        for (int y :
                {
                    3, 8, 13
                }) hline(y, 0, 31);
        near('A', 6, 8);
        near('A', 27, 3);
        near('A', 14, 13);
        near('A', 20, 8);
        near('S', 10, 5);
        near('S', 24, 10);
        near('M', 17, 6);
        break;
    }


    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            if (get(x, y) != '.') continue;
            bool nearRoad = (inb(x, y - 1) && get(x, y - 1) == '=') || (inb(x, y + 1) && get(x, y + 1) == '=') ||
                            (inb(x - 1, y) && get(x - 1, y) == '=') || (inb(x + 1, y) && get(x + 1, y) == '=');
            if (nearRoad && (int)(hash2(x, y, d.seed) % 100) < d.houseDensity) put(x, y, 'h');
        }


    DynArray<int> dist;
    dist.resize(W * H, -1);
    Queue<int> q;
    bool anyWater = false;
    for (int i = 0; i < W * H; ++i) if (cells[i] == '~')
        {
            dist[i] = 0;
            q.enqueue(i);
            anyWater = true;
        }
    while (!q.empty())
    {
        int u = q.dequeue(), ux = u % W, uy = u / W;
        static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k)
        {
            int nx = ux + dx[k], ny = uy + dy[k];
            if (inb(nx, ny) && dist[ny * W + nx] < 0)
            {
                dist[ny * W + nx] = dist[u] + 1;
                q.enqueue(ny * W + nx);
            }
        }
    }
    elev.clear();
    elev.resize(W * H, 0.0);
    for (int i = 0; i < W * H; ++i)
    {
        int x = i % W, y = i / W;
        if (cells[i] == '~')
        {
            elev[i] = -1.0;
            continue;
        }
        double dd = anyWater ? dist[i] : 0.0;
        double e = d.baseElev + d.slope * dd + d.noise * ((hash2(x, y, d.seed + 99) % 1000) / 1000.0);
        switch (cells[i])
        {
        case '=':
            e += 0.10;
            break;
        case 'h':
            e += 0.15;
            break;
        case 'S':
            e += 0.30;
            break;
        case 'M':
            e += 0.50;
            break;
        case 'A':
            e += d.shelterBonus;
            break;
        default:
            break;
        }
        elev[i] = e;
    }
}

void Population::generate(const Graph& g, const ScenarioDef& s)
{
    int n = g.W * g.H;
    groups.clear();
    groups.resize(n, PopGroup());
    evacOrigin.clear();
    evacOrigin.resize(n, 0);
    initialTotal = 0;
    for (int i = 0; i < n; ++i)
    {
        const Node& nd = g.nodes[i];
        unsigned h = hash2(nd.x, nd.y, s.seed + 5);
        PopGroup p;
        switch (nd.type)
        {
        case CellType::House:
            p.adults = 1 + h % 4;
            p.children = (h >> 3) % 4;
            p.elderly = ((h >> 6) % 3 == 0) ? 1 + (h >> 9) % 2 : 0;
            p.vulnerable = ((h >> 12) % 7 == 0) ? 1 : 0;
            break;
        case CellType::School:
            p.children = 30 + h % 30;
            p.adults = 4 + (h >> 5) % 4;
            break;
        case CellType::Hospital:
            p.vulnerable = 12 + h % 10;
            p.elderly = 5;
            p.adults = 8;
            break;
        default:
            break;
        }
        groups[i] = p;
        initialTotal += p.total();
    }
    rebuildBITs();
}

void Population::rebuildBITs()
{
    int n = groups.size();
    remainBIT.init(n);
    evacBIT.init(n);
    for (int i = 0; i < n; ++i)
    {
        if (groups[i].total() > 0) remainBIT.update(i, groups[i].total());
        if (evacOrigin[i] > 0) evacBIT.update(i, evacOrigin[i]);
    }
}

PopGroup Population::take(int node, int n)
{
    PopGroup& g = groups[node];
    PopGroup out;
    int* src[4] = {&g.vulnerable, &g.children, &g.elderly, &g.adults};
    int* dst[4] = {&out.vulnerable, &out.children, &out.elderly, &out.adults};
    for (int i = 0; i < 4 && n > 0; ++i)
    {
        int k = std::min(*src[i], n);
        *src[i] -= k;
        *dst[i] += k;
        n -= k;
    }
    if (out.total() > 0) remainBIT.update(node, -out.total());
    return out;
}

void Population::addDisplaced(int node, int n)
{
    if (n <= 0) return;
    groups[node].adults += n;
    remainBIT.update(node, n);
}

void Population::recordEvacuated(int origin, int n)
{
    evacOrigin[origin] += n;
    evacBIT.update(origin, n);
}


long long Population::remainingInRows(const Graph& g, int r1, int r2) const
{
    return remainBIT.range(r1 * g.W, r2 * g.W + g.W - 1);
}
long long Population::evacuatedInRows(const Graph& g, int r1, int r2) const
{
    return evacBIT.range(r1 * g.W, r2 * g.W + g.W - 1);
}

struct CodeNode
{
    int code;
    int node;
};


static void buildBalanced(BST<int, int>& t, CodeNode* a, int lo, int hi)
{
    if (lo > hi) return;
    int mid = (lo + hi) / 2;
    t.insert(a[mid].code, a[mid].node);
    buildBalanced(t, a, lo, mid - 1);
    buildBalanced(t, a, mid + 1, hi);
}

void ShelterSystem::init(const Graph& g, int totalPop, int seed)
{
    list.clear();
    indexOfNode.clear();
    indexOfNode.resize(g.W * g.H, -1);
    locationBST.clear();
    freeBST.clear();

    int shelters = 0;
    DynArray<CodeNode> codes;
    for (int i = 0; i < g.W * g.H; ++i)
    {
        if (g.nodes[i].type == CellType::Shelter) ++shelters;
        if (g.nodes[i].code > 0) codes.push(CodeNode{g.nodes[i].code, i});
    }
    for (int i = 0; i < g.W * g.H; ++i)
    {
        if (g.nodes[i].type != CellType::Shelter) continue;
        ShelterInfo s;
        s.node = i;
        double share = totalPop * 1.25 / (shelters > 0 ? shelters : 1);
        double var = 0.8 + 0.4 * ((hash2(g.nodes[i].x, g.nodes[i].y, seed) % 100) / 100.0);
        s.baseCapacity = s.capacity = (int)std::ceil(share * var);
        indexOfNode[i] = list.size();
        list.push(s);
    }

    quickSort(codes.data(), codes.size(), [](const CodeNode& a, const CodeNode& b)
    {
        return a.code < b.code;
    });
    buildBalanced(locationBST, codes.data(), 0, codes.size() - 1);
}

void ShelterSystem::applyCapacityFactor(double f)
{
    for (int i = 0; i < list.size(); ++i) list[i].capacity = std::max(1, (int)(list[i].baseCapacity * f));
}

bool ShelterSystem::openNow(int si, int tick) const
{
    const ShelterInfo& s = list[si];
    return !s.floodClosed && tick >= s.closedUntil;
}

int ShelterSystem::freeCapacity(int si, int tick) const
{
    const ShelterInfo& s = list[si];
    if (!openNow(si, tick) || tick < s.fullUntil) return 0;
    int f = s.capacity - s.occupancy - s.reserved;
    return f > 0 ? f : 0;
}

int ShelterSystem::closeByFlood(int si)
{
    ShelterInfo& s = list[si];
    int displaced = s.occupancy;
    s.floodClosed = true;
    s.occupancy = 0;
    return displaced;
}

void ShelterSystem::rebuildFreeIndex(int tick)
{
    freeBST.clear();
    for (int i = 0; i < list.size(); ++i)
        freeBST.insert((long long)freeCapacity(i, tick) * 1000 + i, i);
}

int ShelterSystem::bestFit(int need, int tick) const
{
    (void)tick;
    BST<long long, int>::Node* n = freeBST.ceiling((long long)need * 1000);
    return n ? n->val : -1;
}

const char* eventName(EventType t)
{
    switch (t)
    {
    case EventType::HeavyRain:
        return "Heavy rainfall";
    case EventType::RoadFlood:
        return "Road flooding";
    case EventType::ShelterClosure:
        return "Shelter closure";
    case EventType::ShelterFull:
        return "Shelter full";
    case EventType::TrappedPopulation:
        return "Trapped population";
    default:
        return "Rescue boat deployed";
    }
}

std::string Statistics::sparkline(int width) const
{
    static const char ramp[] = " .:-=+*#%@";
    int n = series.size();
    int start = std::max(0, n - width);
    long long mx = 1;
    for (int i = start; i < n; ++i) mx = std::max(mx, i > 0 ? series[i] - series[i - 1] : 0LL);
    std::string s;
    for (int i = start; i < n; ++i)
    {
        long long d = i > 0 ? series[i] - series[i - 1] : 0;
        if (d < 0) d = 0;
        s += ramp[d * 9 / mx];
    }
    while ((int)s.size() < width) s += ' ';
    return s;
}
