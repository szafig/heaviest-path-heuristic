// Heaviest simple path in an undirected weighted graph.
//
// The problem is NP-hard, so this is a heuristic:
//   extend()  - DFS from the end of the path, append the heaviest branch found
//   detours() - replace an edge a-b with a-x-b or a-x-y-b if that's heavier
//   main loop - cut off the tail, regrow it with random tweaks, keep if not worse
#include <bits/stdc++.h>
using namespace std;

const double TIME_LIMIT = 10;
const int NO_EDGE = INT_MIN;

const char UNUSED = 0;
const char ON_PATH = 1;
const char VISITED = 2; // temporarily, during a DFS

int n;
vector<vector<pair<int, int>>> adj; // (neighbour, weight), sorted by neighbour
vector<int> path;
vector<char> state;
long long pathWeight = 0;

mt19937 rng(54321);
auto startTime = chrono::steady_clock::now();

double elapsedSeconds() {
    auto now = chrono::steady_clock::now();
    return chrono::duration<double>(now - startTime).count();
}

double random01() {
    return uniform_real_distribution<double>(0.0, 1.0)(rng);
}

// random int in [0, k)
int randomBelow(int k) {
    return uniform_int_distribution<int>(0, k - 1)(rng);
}

// binary search in the shorter adjacency list
int weight(int a, int b) {
    if (adj[a].size() > adj[b].size()) {
        swap(a, b);
    }
    auto it = lower_bound(adj[a].begin(), adj[a].end(), make_pair(b, INT_MIN));
    if (it != adj[a].end() && it->first == b) {
        return it->second;
    }
    return NO_EDGE;
}

void pushNode(int v) {
    if (!path.empty()) {
        pathWeight += weight(path.back(), v);
    }
    path.push_back(v);
    state[v] = ON_PATH;
}

void popNode() {
    int v = path.back();
    path.pop_back();
    state[v] = UNUSED;
    if (!path.empty()) {
        pathWeight -= weight(path.back(), v);
    }
}

void clearPath() {
    while (!path.empty()) {
        popNode();
    }
}

// extending the path

// These get re-randomized every round in main.
double crowdWeight = 10; // preference for nodes with few free neighbours
double noise = 1;
int budget = INT_MAX;    // max nodes a single DFS can visit

int countFreeNeighbours(int v) {
    int count = 0;
    for (auto [u, w] : adj[v]) {
        if (state[u] == UNUSED) {
            count++;
            if (count == 20) {
                break; // enough, 20 already counts as "many"
            }
        }
    }
    return count;
}

// Higher = DFS tries it earlier. Heavy edges are good, and nodes with few free
// neighbours should be visited now before they get cut off.
double score(int v, int w) {
    int freeNeighbours = countFreeNeighbours(v);
    if (freeNeighbours == 0) {
        freeNeighbours = 50; // dead end, try it last
    }
    return w - crowdWeight * freeNeighbours + noise * random01();
}

vector<int> neighboursByScore(int v) {
    vector<pair<double, int>> candidates;
    for (auto [u, w] : adj[v]) {
        if (state[u] == UNUSED) {
            candidates.push_back({score(u, w), u});
        }
    }
    sort(candidates.begin(), candidates.end(), greater<pair<double, int>>());

    vector<int> order;
    for (auto [s, u] : candidates) {
        order.push_back(u);
    }
    return order;
}

vector<int> parent;
vector<long long> dist; // distance from the DFS root

struct Frame {
    int node;
    vector<int> order;
    size_t next = 0;
};

// Iterative DFS from the end of the path. Appends the heaviest branch found,
// returns false if nothing improves the path.
bool extend() {
    int root = path.back();
    int best = root;
    dist[root] = 0;

    vector<Frame> stack;
    vector<int> visited;
    stack.push_back({root, neighboursByScore(root)});

    while (!stack.empty() && (int)visited.size() < budget) {
        Frame& top = stack.back();

        if (top.next == top.order.size()) {
            stack.pop_back();
            continue;
        }

        int v = top.node;
        int u = top.order[top.next];
        top.next++;
        if (state[u] != UNUSED) {
            continue;
        }

        state[u] = VISITED;
        visited.push_back(u);
        parent[u] = v;
        dist[u] = dist[v] + weight(v, u);
        if (dist[u] > dist[best]) {
            best = u;
        }
        stack.push_back({u, neighboursByScore(u)});
    }

    for (int v : visited) {
        state[v] = UNUSED;
    }
    if (dist[best] <= 0) {
        return false;
    }

    vector<int> branch;
    for (int v = best; v != root; v = parent[v]) {
        branch.push_back(v);
    }
    reverse(branch.begin(), branch.end());
    for (int v : branch) {
        pushNode(v);
    }
    return true;
}

// detours

// For each edge a-b on the path (from index `from` on), try to replace it
// with a-x-b or a-x-y-b using free nodes, and take the best gain.
void detours(int from) {
    for (int i = max(0, from); i + 1 < (int)path.size(); i++) {
        int a = path[i];
        int b = path[i + 1];
        int oldWeight = weight(a, b);

        long long bestGain = 0;
        vector<int> bestInsert;

        for (auto [x, ax] : adj[a]) {
            if (state[x] != UNUSED) {
                continue;
            }

            // a-x-b
            int xb = weight(x, b);
            if (xb != NO_EDGE) {
                long long gain = (long long)ax + xb - oldWeight;
                if (gain > bestGain) {
                    bestGain = gain;
                    bestInsert = {x};
                }
            }

            // a-x-y-b, skipped for high-degree nodes (too slow)
            if ((long long)adj[a].size() * adj[x].size() > 4000) {
                continue;
            }
            for (auto [y, xy] : adj[x]) {
                if (y == a || state[y] != UNUSED) {
                    continue;
                }
                int yb = weight(y, b);
                if (yb == NO_EDGE) {
                    continue;
                }
                long long gain = (long long)ax + xy + yb - oldWeight;
                if (gain > bestGain) {
                    bestGain = gain;
                    bestInsert = {x, y};
                }
            }
        }

        if (bestInsert.empty()) {
            continue;
        }
        path.insert(path.begin() + i + 1, bestInsert.begin(), bestInsert.end());
        for (int v : bestInsert) {
            state[v] = ON_PATH;
        }
        pathWeight += bestGain;
        i += bestInsert.size(); // skip the inserted nodes
    }
}

// Alternate extend() and detours() until nothing changes.
void improve(int from) {
    for (int pass = 0; pass < 50; pass++) {
        if (elapsedSeconds() > TIME_LIMIT) {
            break;
        }
        long long before = pathWeight;

        while (extend()) {
        }
        detours(from);

        if (pathWeight == before) {
            break;
        }
    }
}

// input

void readGraph() {
    int m;
    if (scanf("%d %d", &n, &m) != 2) {
        exit(0);
    }
    adj.resize(n);
    for (int i = 0; i < m; i++) {
        int u, v, w;
        if (scanf("%d %d %d", &u, &v, &w) != 3) {
            break;
        }
        if (u == v) {
            continue; // self-loops are useless here
        }
        adj[u].push_back({v, w});
        adj[v].push_back({u, w});
    }

    // sort by neighbour, keep only the heaviest of parallel edges
    for (auto& list : adj) {
        sort(list.begin(), list.end(), [](const pair<int, int>& p, const pair<int, int>& q) {
            if (p.first != q.first) {
                return p.first < q.first;
            }
            return p.second > q.second;
        });
        list.erase(unique(list.begin(), list.end(), [](const pair<int, int>& p, const pair<int, int>& q) {
            return p.first == q.first;
        }), list.end());
    }
}

// Marks the component of s in `seen` and returns its lowest-degree node.
int lowestDegreeNodeInComponent(int s, vector<char>& seen) {
    int lowest = s;
    vector<int> todo = {s};
    seen[s] = 1;
    while (!todo.empty()) {
        int v = todo.back();
        todo.pop_back();
        if (adj[v].size() < adj[lowest].size()) {
            lowest = v;
        }
        for (auto [u, w] : adj[v]) {
            if (!seen[u]) {
                seen[u] = 1;
                todo.push_back(u);
            }
        }
    }
    return lowest;
}

int main() {
    readGraph();
    state.assign(n, UNUSED);
    parent.assign(n, -1);
    dist.assign(n, 0);

    vector<int> bestPath = {0};
    long long bestWeight = 0;

    // Initial path: try one per component, starting from its lowest-degree
    // node and growing both ends.
    vector<char> seen(n, 0);
    for (int s = 0; s < n; s++) {
        if (elapsedSeconds() > 0.3 * TIME_LIMIT) {
            break;
        }
        if (seen[s] || adj[s].empty()) {
            continue;
        }
        int start = lowestDegreeNodeInComponent(s, seen);

        clearPath();
        pushNode(start);
        improve(0);
        reverse(path.begin(), path.end());
        improve(0);

        if (pathWeight > bestWeight) {
            bestWeight = pathWeight;
            bestPath = path;
        }
    }

    clearPath();
    for (int v : bestPath) {
        pushNode(v);
    }

    // Local search: cut the tail, regrow it, undo if it got worse.
    while (path.size() >= 2 && elapsedSeconds() < TIME_LIMIT) {
        // mostly small cuts (1..60), sometimes a big one
        int maxCut = path.size() - 1;
        bool bigCut = random01() < 0.05;
        int cut;
        if (bigCut) {
            cut = 1 + randomBelow(maxCut);
            budget = INT_MAX;
        } else {
            cut = 1 + randomBelow(min(60, maxCut));
            budget = 16 + randomBelow(8 * cut + 64); // small cut, cheap regrow
        }

        crowdWeight = random01() * 30;
        noise = random01() * 40;

        long long oldWeight = pathWeight;
        vector<int> removed(path.end() - cut, path.end());

        for (int k = 0; k < cut; k++) {
            popNode();
        }
        int kept = path.size();
        improve(kept - 1);

        if (pathWeight >= oldWeight) {
            // accept ties too, lets the path change shape
            if (pathWeight > bestWeight) {
                bestWeight = pathWeight;
                bestPath = path;
            }
        } else {
            while ((int)path.size() > kept) {
                popNode();
            }
            for (int v : removed) {
                pushNode(v);
            }
        }
    }

    string out = to_string(bestPath.size()) + "\n";
    for (size_t i = 0; i < bestPath.size(); i++) {
        if (i > 0) {
            out += ' ';
        }
        out += to_string(bestPath[i]);
    }
    out += '\n';
    fputs(out.c_str(), stdout);
    return 0;
}