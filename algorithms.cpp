#include "algorithms.h"
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <cstdio>
#include <algorithm>

static int prec(char o) { return o == '^' ? 3 : (o == '*' || o == '/') ? 2 : 1; }

std::string Token::str() const {
    if (kind == 'n') { std::ostringstream os; os << num; return os.str(); }
    if (kind == 'v') return std::string(1, var);
    if (kind == 'o') return std::string(1, op);
    return std::string(1, kind);
}

bool RiskEngine::tokenize(const std::string& s, DynArray<Token>& out, std::string& err) {
    size_t i = 0;
    char prev = 'o';
    out.clear();
    while (i < s.size()) {
        char c = s[i];
        if (isspace((unsigned char)c)) { ++i; continue; }
        Token t;
        if (isdigit((unsigned char)c) || c == '.') {
            char* e; double v = strtod(s.c_str() + i, &e);
            if (e == s.c_str() + i) { err = "bad number"; return false; }
            i = e - s.c_str(); t.kind = 'n'; t.num = v; out.push(t); prev = 'n';
        } else if (isalpha((unsigned char)c)) {
            char u = (char)toupper((unsigned char)c);
            if (u != 'W' && u != 'P' && u != 'V' && u != 'D') { err = std::string("unknown variable '") + c + "' (use W,P,V,D)"; return false; }
            t.kind = 'v'; t.var = u; out.push(t); prev = 'v'; ++i;
        } else if (c == '(') { t.kind = '('; out.push(t); prev = '('; ++i; }
        else if (c == ')') { t.kind = ')'; out.push(t); prev = ')'; ++i; }
        else if (strchr("+-*/^", c)) {
            if (c == '-' && (prev == 'o' || prev == '(')) {
                Token m; m.kind = 'n'; m.num = -1; out.push(m);
                t.kind = 'o'; t.op = '*'; out.push(t);
            } else if (c == '+' && (prev == 'o' || prev == '(')) {
                /* unary plus: ignore */
            } else { t.kind = 'o'; t.op = c; out.push(t); }
            prev = 'o'; ++i;
        } else { err = std::string("unexpected character '") + c + "'"; return false; }
    }
    return out.size() > 0;
}


bool RiskEngine::convert(const DynArray<Token>& in, DynArray<Token>& out, bool prefixMode, std::string& err) {
    Stack<Token> st;
    out.clear();
    for (int i = 0; i < in.size(); ++i) {
        const Token& t = in[i];
        ++g_ops.expr;
        if (t.kind == 'n' || t.kind == 'v') out.push(t);
        else if (t.kind == 'o') {
            while (!st.empty() && st.top().kind == 'o') {
                int pt = prec(st.top().op), pc = prec(t.op);
                bool eq = prefixMode ? (t.op == '^') : (t.op != '^');
                if (pt > pc || (pt == pc && eq)) out.push(st.pop()); else break;
            }
            st.push(t);
        } else if (t.kind == '(') st.push(t);
        else {
            while (!st.empty() && st.top().kind != '(') out.push(st.pop());
            if (st.empty()) { err = "mismatched parentheses"; return false; }
            st.pop();
        }
    }
    while (!st.empty()) {
        if (st.top().kind == '(') { err = "mismatched parentheses"; return false; }
        out.push(st.pop());
    }
    return true;
}

bool RiskEngine::setFormula(const std::string& infix, std::string& err) {
    DynArray<Token> toks, post, rev, tmp, pre;
    if (!tokenize(infix, toks, err)) return false;
    if (!convert(toks, post, false, err)) return false;

    for (int i = toks.size() - 1; i >= 0; --i) {
        Token t = toks[i];
        if (t.kind == '(') t.kind = ')'; else if (t.kind == ')') t.kind = '(';
        rev.push(t);
    }
    if (!convert(rev, tmp, true, err)) return false;
    for (int i = tmp.size() - 1; i >= 0; --i) pre.push(tmp[i]);


    DynArray<Token> keepPost = postfix_, keepPre = prefix_;
    std::string keepInfix = infix_; bool keepValid = valid_;
    postfix_ = post; prefix_ = pre; infix_ = infix; valid_ = true;
    Stack<double> chk; bool ok = true;
    for (int i = 0; i < post.size() && ok; ++i) {
        if (post[i].kind == 'o') { if (chk.size() < 2) ok = false; else { chk.pop(); } }
        else chk.push(1.0);
    }
    if (!ok || chk.size() != 1) {
        postfix_ = keepPost; prefix_ = keepPre; infix_ = keepInfix; valid_ = keepValid;
        err = "malformed expression (operand/operator mismatch)";
        return false;
    }
    return true;
}

double RiskEngine::varValue(char v, double W, double P, double V, double D) {
    return v == 'W' ? W : v == 'P' ? P : v == 'V' ? V : D;
}
static double apply(char op, double a, double b) {
    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return b == 0 ? 0 : a / b;
        default:  return std::pow(a, b);
    }
}

double RiskEngine::evaluate(double W, double P, double V, double D) const {
    if (!valid_) return 0;
    Stack<double> st;
    for (int i = 0; i < postfix_.size(); ++i) {
        const Token& t = postfix_[i];
        ++g_ops.expr;
        if (t.kind == 'n') st.push(t.num);
        else if (t.kind == 'v') st.push(varValue(t.var, W, P, V, D));
        else { double b = st.pop(), a = st.pop(); st.push(apply(t.op, a, b)); }
    }
    return st.pop();
}

double RiskEngine::evaluatePrefix(double W, double P, double V, double D) const {
    if (!valid_) return 0;
    Stack<double> st;
    for (int i = prefix_.size() - 1; i >= 0; --i) {
        const Token& t = prefix_[i];
        ++g_ops.expr;
        if (t.kind == 'n') st.push(t.num);
        else if (t.kind == 'v') st.push(varValue(t.var, W, P, V, D));
        else { double a = st.pop(), b = st.pop(); st.push(apply(t.op, a, b)); }
    }
    return st.pop();
}

RiskLevel RiskEngine::classify(double r) const {
    if (r < 4.0) return RiskLevel::Safe;
    if (r < 7.0) return RiskLevel::Warning;
    if (r < 11.0) return RiskLevel::Danger;
    return RiskLevel::Critical;
}

std::string RiskEngine::postfixString() const {
    std::string s; for (int i = 0; i < postfix_.size(); ++i) s += postfix_[i].str() + " "; return s;
}
std::string RiskEngine::prefixString() const {
    std::string s; for (int i = 0; i < prefix_.size(); ++i) s += prefix_[i].str() + " "; return s;
}

void RouteEngine::finish(const Graph& g, const DynArray<int>& par, int target, RouteResult& r) {
    Stack<int> st;
    for (int v = target; v != -1; v = par[v]) st.push(v);
    while (!st.empty()) r.path.pushBack(st.pop());
    r.target = target; r.found = true; r.hops = r.path.size() - 1;
    r.cost = 0;
    SinglyLinkedList<int>::Node* p = r.path.head();
    while (p && p->next) { r.cost += g.edgeCost(p->val, p->next->val); p = p->next; }
}


void RouteEngine::buildSafetyField(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal,
                                   DynArray<double>& dist, DynArray<int>& nextHop, DynArray<int>& dest) {
    int n = g.W * g.H;
    dist.clear(); dist.resize(n, INF_DIST);
    nextHop.clear(); nextHop.resize(n, -1);
    dest.clear(); dest.resize(n, -1);
    Heap<DistEntry, MinDist> pq;
    lastSettled = 0;
    for (int i = 0; i < n; ++i)
        if (goal[i] && pass[i]) { dist[i] = 0; dest[i] = i; pq.push(DistEntry{0, i}); }
    while (!pq.empty()) {
        DistEntry cur = pq.pop();
        if (cur.d > dist[cur.node]) continue;
        ++lastSettled; ++g_ops.dijkstra;
        const DynArray<Edge>& es = g.adj[cur.node];
        for (int k = 0; k < es.size(); ++k) {
            const Edge& e = es[k];
            if (e.blocked || !pass[e.to]) continue;
            double nd = cur.d + e.cost;
            if (nd < dist[e.to]) {
                dist[e.to] = nd; nextHop[e.to] = cur.node; dest[e.to] = dest[cur.node];
                pq.push(DistEntry{nd, e.to});
            }
        }
    }
}


SinglyLinkedList<int> RouteEngine::pathFromField(int from, const DynArray<int>& nextHop) const {
    SinglyLinkedList<int> path;
    for (int v = from; v != -1; v = nextHop[v]) path.pushBack(v);
    return path;
}

RouteResult RouteEngine::bfs(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const {
    RouteResult r;
    int n = g.W * g.H;
    if (!pass[from]) return r;
    DynArray<int> par; par.resize(n, -2);
    Queue<int> q;
    par[from] = -1; q.enqueue(from);
    int found = -1;
    while (!q.empty()) {
        int u = q.dequeue(); ++g_ops.bfs;
        r.order.push(u);
        if (goal[u] && pass[u]) { found = u; break; }
        for (int k = 0; k < g.adj[u].size(); ++k) {
            const Edge& e = g.adj[u][k];
            if (e.blocked || par[e.to] != -2) continue;
            par[e.to] = u; q.enqueue(e.to);
        }
    }
    r.visited = r.order.size();
    if (found >= 0) finish(g, par, found, r);
    return r;
}

RouteResult RouteEngine::dijkstra(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const {
    RouteResult r;
    int n = g.W * g.H;
    if (!pass[from]) return r;
    DynArray<double> dist; dist.resize(n, INF_DIST);
    DynArray<int> par; par.resize(n, -1);
    DynArray<char> done; done.resize(n, 0);
    Heap<DistEntry, MinDist> pq;
    dist[from] = 0; pq.push(DistEntry{0, from});
    int found = -1;
    while (!pq.empty()) {
        DistEntry cur = pq.pop();
        if (done[cur.node]) continue;
        done[cur.node] = 1; ++g_ops.dijkstra;
        r.order.push(cur.node);
        if (goal[cur.node] && pass[cur.node]) { found = cur.node; break; }
        for (int k = 0; k < g.adj[cur.node].size(); ++k) {
            const Edge& e = g.adj[cur.node][k];
            if (e.blocked) continue;
            double nd = cur.d + e.cost;
            if (nd < dist[e.to]) { dist[e.to] = nd; par[e.to] = cur.node; pq.push(DistEntry{nd, e.to}); }
        }
    }
    r.visited = r.order.size();
    if (found >= 0) finish(g, par, found, r);
    return r;
}

RouteResult RouteEngine::dfsBacktrack(const Graph& g, const DynArray<char>& pass, const DynArray<char>& goal, int from) const {
    RouteResult r;
    int n = g.W * g.H;
    if (!pass[from]) return r;
    DynArray<char> vis; vis.resize(n, 0);
    DynArray<int> ei; ei.resize(n, 0);
    Stack<int> path;
    path.push(from); vis[from] = 1; r.order.push(from);
    int found = -1;
    while (!path.empty()) {
        int u = path.top(); ++g_ops.dfs;
        if (goal[u] && pass[u]) { found = u; break; }
        bool moved = false;
        while (ei[u] < g.adj[u].size()) {
            const Edge& e = g.adj[u][ei[u]++];
            if (e.blocked || vis[e.to]) continue;
            vis[e.to] = 1; r.order.push(e.to); path.push(e.to);
            moved = true; break;
        }
        if (!moved) path.pop();
    }
    r.visited = r.order.size();
    if (found >= 0) {
        for (int i = 0; i < path.size(); ++i) r.path.pushBack(path.at(i));
        r.target = found; r.found = true; r.hops = r.path.size() - 1;
        SinglyLinkedList<int>::Node* p = r.path.head();
        while (p && p->next) { r.cost += g.edgeCost(p->val, p->next->val); p = p->next; }
    }
    return r;
}

int RouteEngine::labelRegions(const Graph& g, const DynArray<char>& pass, DynArray<int>& comp) const {
    int n = g.W * g.H, c = 0;
    comp.clear(); comp.resize(n, -1);
    Stack<int> st;
    for (int s = 0; s < n; ++s) {
        if (!pass[s] || comp[s] != -1) continue;
        comp[s] = c; st.push(s);
        while (!st.empty()) {
            int u = st.pop(); ++g_ops.dfs;
            for (int k = 0; k < g.adj[u].size(); ++k) {
                const Edge& e = g.adj[u][k];
                if (e.blocked || !pass[e.to] || comp[e.to] != -1) continue;
                comp[e.to] = c; st.push(e.to);
            }
        }
        ++c;
    }
    return c;
}

static bool before(const RiskEntry& a, const RiskEntry& b) { return a.key > b.key; }

void PriorityEngine::rebuild(const DynArray<RiskEntry>& entries) {
    heap_.clear();
    for (int i = 0; i < entries.size(); ++i) heap_.push(entries[i]);
}

DynArray<RiskEntry> PriorityEngine::topN(int n) const {
    Heap<RiskEntry, HigherRisk> copy = heap_;
    DynArray<RiskEntry> out;
    while (!copy.empty() && out.size() < n) out.push(copy.pop());
    return out;
}

SortStats PriorityEngine::rankAuto(DynArray<RiskEntry>& v, std::string& name) const {
    int n = v.size();
    if (n < 2) { name = "(nothing to sort)"; return SortStats(); }
    if (n <= 12) { name = "Insertion Sort"; return insertionSort(v.data(), n, before); }
    if (n <= 64) { name = "Quick Sort";     return quickSort(v.data(), n, before); }
    name = "Merge Sort";                    return mergeSort(v.data(), n, before);
}

std::vector<std::string> PriorityEngine::compareSorts(const DynArray<RiskEntry>& v) const {
    static const char* names[5] = {"Bubble", "Selection", "Insertion", "Quick", "Merge"};
    std::vector<std::string> out;
    int n = v.size();
    char buf[160];
    snprintf(buf, sizeof buf, "Sorting %d zones by risk (descending):", n);
    out.push_back(buf);
    for (int k = 0; k < 5; ++k) {
        DynArray<RiskEntry> c = v;
        SortStats s;
        if (n > 1) {
            switch (k) {
                case 0: s = bubbleSort(c.data(), n, before); break;
                case 1: s = selectionSort(c.data(), n, before); break;
                case 2: s = insertionSort(c.data(), n, before); break;
                case 3: s = quickSort(c.data(), n, before); break;
                default: s = mergeSort(c.data(), n, before); break;
            }
        }
        snprintf(buf, sizeof buf, "  %-9s comparisons %-8lld swaps/moves %-8lld", names[k], s.cmp, s.swp);
        out.push_back(buf);
    }
    return out;
}

int Boat::cellAt(int tick) const {
    if (route.size() == 0 || tick >= busyUntil) return -1;
    int elapsed = tick - departTick;
    if (elapsed < 0) return -1;
    int steps = elapsed <= legTicks ? elapsed * BOAT_SPEED : (2 * legTicks - elapsed) * BOAT_SPEED;
    int idx = std::max(0, std::min(route.size() - 1, steps));
    return route[idx];
}

void RescueSystem::init(int boats) {
    ring.clear(); convoys.clear(); nextBoatId = 1;
    for (int i = 0; i < boats; ++i) addBoat();
}

void RescueSystem::addBoat() {
    Boat b; b.id = nextBoatId++;
    ring.insert(b);
}


Boat* RescueSystem::acquireIdleBoat(int tick) {
    for (int i = 0; i < ring.size(); ++i) {
        Boat* b = &ring.current();
        ring.advance();
        if (b->busyUntil <= tick) return b;
    }
    return nullptr;
}

int RescueSystem::busyCount(int tick) {
    int c = 0;
    for (int i = 0; i < ring.size(); ++i) if (ring.at(i).busyUntil > tick) ++c;
    return c;
}

bool RescueSystem::waterRoute(const Graph& g, const DynArray<double>& depth, const DynArray<char>& goal,
                              int from, DynArray<int>& route) {
    int n = g.W * g.H;
    DynArray<int> par; par.resize(n, -2);
    Queue<int> q;
    par[from] = -1; q.enqueue(from);
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    int found = -1;
    while (!q.empty() && found < 0) {
        int u = q.dequeue(); ++g_ops.bfs;
        int ux = u % g.W, uy = u / g.W;
        for (int k = 0; k < 4; ++k) {
            int nx = ux + dx[k], ny = uy + dy[k];
            if (!g.inBounds(nx, ny)) continue;
            int v = ny * g.W + nx;
            if (par[v] != -2) continue;
            bool navigable = g.nodes[v].type == CellType::River || depth[v] >= 0.3;
            if (goal[v]) { par[v] = u; found = v; break; }
            if (navigable) { par[v] = u; q.enqueue(v); }
        }
    }
    if (found < 0) return false;
    Stack<int> st;
    for (int v = found; v != -1; v = par[v]) st.push(v);
    route.clear();
    while (!st.empty()) route.push(st.pop());
    return true;
}

DynArray<Boat> RescueSystem::exportBoats() {
    DynArray<Boat> out;
    for (int i = 0; i < ring.size(); ++i) out.push(ring.at(i));
    return out;
}
void RescueSystem::importBoats(const DynArray<Boat>& b) {
    ring.clear();
    for (int i = 0; i < b.size(); ++i) ring.insert(b[i]);
}
DynArray<Convoy> RescueSystem::exportConvoys() const {
    DynArray<Convoy> out;
    for (int i = 0; i < convoys.size(); ++i) out.push(convoys.at(i));
    return out;
}
void RescueSystem::importConvoys(const DynArray<Convoy>& c) {
    convoys.clear();
    for (int i = 0; i < c.size(); ++i) convoys.push(c[i]);
}

static const char* kNames[OperationPlanner::N] = {
    "Broadcast flood warning", "Open shelters", "Clear safe corridors", "Prepare rescue boats",
    "Evacuate hospitals", "Evacuate schools", "Evacuate households", "Rescue isolated groups",
    "Distribute relief"};


static const int kDeps[][2] = {
    {0, 1}, {0, 3}, {1, 2}, {1, 4}, {2, 4}, {2, 5}, {4, 6}, {5, 6}, {3, 7}, {1, 7}, {6, 8}, {7, 8}};
static const int kDepCount = sizeof(kDeps) / sizeof(kDeps[0]);

const char* OperationPlanner::name(int op) { return kNames[op]; }
int OperationPlanner::depCount() { return kDepCount; }
void OperationPlanner::dep(int k, int& from, int& to) { from = kDeps[k][0]; to = kDeps[k][1]; }

void OperationPlanner::reset() {
    for (int i = 0; i < N; ++i) act[i] = -1;
    computeOrder();
}

bool OperationPlanner::computeOrder() {
    order.clear();
    int indeg[N] = {0};
    for (int k = 0; k < kDepCount; ++k) ++indeg[kDeps[k][1]];
    Queue<int> q;
    for (int i = 0; i < N; ++i) if (indeg[i] == 0) q.enqueue(i);
    while (!q.empty()) {
        int u = q.dequeue(); ++g_ops.topo;
        order.push(u);
        for (int k = 0; k < kDepCount; ++k)
            if (kDeps[k][0] == u && --indeg[kDeps[k][1]] == 0) q.enqueue(kDeps[k][1]);
    }
    return order.size() == N;
}

void OperationPlanner::schedule(int tick) {
    for (int i = 0; i < N; ++i) act[i] = -1;
    for (int i = 0; i < order.size(); ++i) {
        int u = order[i], t = tick;
        for (int k = 0; k < kDepCount; ++k)
            if (kDeps[k][1] == u) t = std::max(t, act[kDeps[k][0]] + 1);
        act[u] = t;
    }
}
