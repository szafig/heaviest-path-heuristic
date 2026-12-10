# Heaviest Path Heuristic

My attempt at a simple heuristic for the longest path problem: finding the heaviest simple path in an undirected weighted graph. The problem is NP-hard, so this doesn't guarantee the optimum. It tries to find a good path within a time limit.

## How it works

1. Build a starting path by running a greedy DFS from a low-degree node.
2. Improve it by inserting detours (replacing `a-b` with `a-x-b` or `a-x-y-b` when that's heavier).
3. Repeatedly cut off the end of the path, regrow it with some randomness, and keep the result if it isn't worse.

## Usage

```
g++ -O2 -std=c++17 heaviest_path.cpp -o heaviest_path
./heaviest_path < input.txt
```

**Input:** a first line `n m` (number of nodes and edges), then `m` lines of `u v w` (edge between nodes `u` and `v` with weight `w`). Nodes are numbered from 0.

**Output:** the number of nodes in the path, then the nodes in order.

The program runs for about 10 seconds (`TIME_LIMIT` in the code), even on tiny graphs. See [About the time limit](#about-the-time-limit) before you wait for it.

## Small example

Input (`input.txt`):

```
6 8
0 1 4
1 2 3
2 3 5
3 4 2
1 3 6
0 2 1
4 5 7
3 5 2
```

This is a graph with 6 nodes and 8 edges.

Run:

```
./heaviest_path < input.txt
```

Output:

```
6
5 4 3 2 1 0
```

The path visits all 6 nodes: `5 -> 4 -> 3 -> 2 -> 1 -> 0`.
Its total weight is 7 + 2 + 5 + 3 + 4 = **21**.

Since the graph is undirected, the same path read backwards (`0 1 2 3 4 5`) is equally valid, so the program may print either direction.

## Benchmark graphs

The `examples/` folder has three larger graphs in the same input format:

| Example | Nodes | Edges | Optimum | My score | Quality |
|---------|-------|-------|---------|----------|---------|
| small   | 1,000   | 5,000   | 51,680  | 47,316  | ~92% |
| medium  | 15,000  | 50,000  | 761,046 | 669,805 | ~88% |
| full    | 150,000 | 500,000 | 7,570,888 | 6,602,983 | ~87% |

Quality is my score divided by the optimum. Weights are the total path weight.

## About the time limit

The 10 second limit is mostly a safety cutoff, not a tuned value. The search stalls long before it runs out. On the medium graph, a 0.2 s limit and a 10 s limit give virtually the same result. The limit is there only so the local search doesn't keep going forever once it has stopped improving.

In practice this means:

- You don't need to wait the full 10 seconds to see what the heuristic can do. Lower `TIME_LIMIT` for faster runs.
- Running it longer won't make the result better. To improve the scores above, the search itself needs to change (for example a better way to escape local optima), not the time budget.

## Notes

- Parallel edges between the same two nodes: only the heaviest is kept.
- Self-loops are ignored.
- The result is a heuristic and is not guaranteed to be optimal.
- The output can vary between runs of different code versions because of the random tweaks, although the random seed is fixed in the code.