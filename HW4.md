### CE 6320: Applied Data Structures and Algorithms (Fall 2026)
### Prof. Mohamed Ibrahim
### Homework #4
### Brock Carey

# Problem 1: True/False Questions

## 1. Answers with Explanations

### (1) Matrix chain multiplication has Θ(n²) subproblems and Θ(n³) runtime.

**Answer: True**

**Explanation:** Matrix chain multiplication with DP considers all subchains $A_i$ to $A_j$ where $1 \leq i \leq j \leq n$. The number of such subchains is $\binom{n+1}{2} = \frac{n(n+1)}{2} = \Theta(n^2)$ subproblems. For each subproblem, we try all possible split points $k$, requiring $O(n)$ work. With $\Theta(n^2)$ subproblems and $O(n)$ work per subproblem, the total runtime is $\Theta(n^3)$.

### (2) In an adjacency matrix, checking whether an edge exists takes Θ(1).

**Answer: True**

**Explanation:** An adjacency matrix is a 2D array where `adjacency[u][v]` represents the presence or weight of an edge from vertex $u$ to $v$. Accessing any element in a 2D array takes constant time $\Theta(1)$ with direct indexing, regardless of the size of the graph.

### (3) In Ford–Fulkerson, augmenting path order affects both time and final flow.

**Answer: False**

**Explanation:** The final maximum flow value is independent of the order in which augmenting paths are chosen; this is guaranteed by the max-flow min-cut theorem. However, the order does significantly affect runtime. Poor path selection can lead to exponential time complexity in the original Ford-Fulkerson algorithm, while Edmonds-Karp (which uses BFS) guarantees polynomial time by always choosing shortest augmenting paths.

### (4) Dijkstra's algorithm is a special case of dynamic programming.

**Answer: False**

**Explanation:** Dijkstra's algorithm is a greedy algorithm, not a dynamic programming algorithm. While some solutions use DP formulations, Dijkstra uses the greedy property that once a vertex is selected with minimum distance, that distance is optimal. DP requires solving all subproblems optimally and combining them, whereas Dijkstra builds the solution incrementally with a greedy choice at each step.

### (5) Removing any edge from a minimum spanning tree causes the graph to become disconnected.

**Answer: True**

**Explanation:** A minimum spanning tree spans all $V$ vertices with exactly $V-1$ edges and contains no cycles. Each edge in a tree is a bridge. Removing any single edge from a tree disconnects it into two separate components because there is no alternative path connecting those components within the tree structure.

### (6) In divide-and-conquer, the conquer step always involves recursion.

**Answer: False**

**Explanation:** Divide-and-conquer has three phases: divide, conquer, and combine. While the conquer step typically involves recursively solving smaller subproblems, the emphasis on "always" is too strong. Base cases represent stopping points where recursion does not occur, and some problems can be solved iteratively in the conquer phase.

### (7) If a graph has exactly one simple path between every pair of vertices, it must be a tree.

**Answer: True**

**Explanation:** A tree on $n$ vertices has exactly $n-1$ edges and is connected with no cycles. If there is exactly one simple path between every pair of vertices, the graph is connected. If there were any cycle, there would be at least two distinct simple paths between some pair of vertices in that cycle, contradicting the uniqueness condition. Therefore, the graph must be acyclic and connected, which defines a tree.

### (8) In a residual graph, reverse edges always represent cancelling some previous flow.

**Answer: False**

**Explanation:** In a residual graph, reverse edges are added to allow the algorithm to "undo" or cancel previous flow decisions. However, using a reverse edge does not always represent cancelling flow—it can represent rerouting flow. Additionally, in the initial residual graph before any flow is sent, reverse edges with capacity 0 exist in anticipation of future flow but do not represent cancelling any previous flow.

### (9) In Prim's algorithm, the chosen edge is always globally minimal.

**Answer: False**

**Explanation:** In Prim's algorithm, at each step we choose the minimum-weight edge connecting a vertex in the current tree to a vertex outside the tree. This edge is minimal only among the edges crossing the cut between MST and non-MST vertices (the cut property), not globally minimal among all edges in the graph.

### (10) The recurrence T(n) = 3T(n/3) + n solves to Θ(n log n).

**Answer: True**

**Explanation:** Using the Master Theorem with $a = 3$, $b = 3$, $f(n) = n$:
- $n^{\log_b a} = n^{\log_3 3} = n^1 = n$
- $f(n) = \Theta(n) = \Theta(n^{\log_b a})$
- This is Case 2 (the work per level is linear and there are $\log_3 n$ levels): $T(n) = \Theta(n^{\log_3 3} \cdot \log n) = \Theta(n \log n)$

## 2. Summary Table

| # | Statement | Answer | Key Point |
|---:|---|:---:|---|
| 1 | Matrix chain: $\Theta(n^2)$ subproblems, $\Theta(n^3)$ runtime | True | $\Theta(n^2)$ subproblems with $O(n)$ work each |
| 2 | Adjacency matrix edge check: $\Theta(1)$ | True | Direct array indexing |
| 3 | F-F: path order affects both time and flow | False | Flow is invariant; time varies |
| 4 | Dijkstra is DP | False | Dijkstra is greedy |
| 5 | Removing MST edge disconnects graph | True | No cycles in a tree |
| 6 | Divide-and-conquer conquer is always recursive | False | Base cases are non-recursive |
| 7 | One path between every pair → tree | True | Acyclic and connected |
| 8 | Reverse edges always cancel flow | False | Reverse edges enable rerouting |
| 9 | Prim chooses globally minimal edge | False | Minimal only within cut |
| 10 | $T(n) = 3T(n/3) + n$ solves to $\Theta(n \log n)$ | True | Master Theorem Case 2 |

---

# Problem 2: C++ Coding Problems

## 1. Print Neighbors of Vertex v in Adjacency Matrix

```cpp
void printNeighbors(int v, int G[][100], int n) {
    for (int i = 0; i < n; i++) {
        if (G[v][i] != 0) {
            cout << i << " ";
        }
    }
    cout << endl;
}
```

**Complexity:** $O(V)$ where $V$ is the number of vertices.

## 2. Insert Edge (u, v) in Adjacency List

```cpp
void insertEdge(int u, int v) {
    Node* newNode = new Node();
    newNode->v = v;
    newNode->next = G[u];
    G[u] = newNode;
}
```

**Complexity:** $O(1)$ – insertion at the head of a linked list.

## 3. Breadth-First Search (BFS) Using a Queue

```cpp
void bfs(int start, int n) {
    bool visited[n] = {false};
    queue<int> q;
    
    q.push(start);
    visited[start] = true;
    
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        cout << u << " ";
        
        for (Node* node = G[u]; node != nullptr; node = node->next) {
            int v = node->v;
            if (!visited[v]) {
                visited[v] = true;
                q.push(v);
            }
        }
    }
    cout << endl;
}
```

**Complexity:** $O(V + E)$ where $V$ is the number of vertices and $E$ is the number of edges.

## 4. Divide-and-Conquer Maximum Element

```cpp
int rec_max(int A[], int l, int r) {
    if (l == r) {
        return A[l];
    }
    int mid = (l + r) / 2;
    int leftMax = rec_max(A, l, mid);
    int rightMax = rec_max(A, mid + 1, r);
    return (leftMax > rightMax) ? leftMax : rightMax;
}
```

**Complexity:** $O(n)$ – the recurrence is $T(n) = 2T(n/2) + 1$, which solves to $\Theta(n)$ by the Master Theorem.

## 5. Fast Exponentiation (Exponentiation by Squaring)

```cpp
long long fast_pow(long long x, int n) {
    if (n == 0) {
        return 1;
    }
    if (n % 2 == 0) {
        long long half = fast_pow(x, n / 2);
        return half * half;
    } else {
        return x * fast_pow(x, n - 1);
    }
}
```

**Complexity:** $O(\log n)$ – each recursive call reduces the exponent by approximately half.

---

# Problem 3: Algorithm Analysis

## A. Asymptotic Runtime Analysis

### (1) Dijkstra with adjacency matrix + linear search

**Runtime:** $\Theta(V^2)$

**Justification:** 
- Extract minimum: scan all $V$ vertices to find the minimum unvisited distance = $O(V)$
- Number of extractions: $V$
- For each extraction, relax all $V$ outgoing edges from the current vertex = $O(V)$
- **Total:** $V \times (V + V) = \Theta(V^2)$

### (2) Edmonds–Karp

**Runtime:** $\Theta(VE^2)$

**Justification:**
- Edmonds-Karp uses BFS to find augmenting paths: $O(V + E) = O(E)$ per iteration
- Each edge can be a bottleneck $O(V)$ times due to the shortest-path property
- Total augmentations: $O(VE)$
- **Total:** $O(VE) \times O(E) = \Theta(VE^2)$

### (3) Prim with adjacency list + min-heap

**Runtime:** $\Theta((V + E) \log V)$

**Justification:**
- Extract minimum from heap: $O(\log V)$ per vertex, $V$ extractions = $O(V \log V)$
- Relax edges: each of the $E$ edges performs one decrease-key operation = $O(E \log V)$
- **Total:** $O(V \log V + E \log V) = \Theta((V + E) \log V)$

## B. Solve Recurrence Relations

### (1) $T(n) = 2T(n/2) + n$

**Method:** Master Theorem with $a = 2$, $b = 2$, $f(n) = n$

- $n^{\log_b a} = n^{\log_2 2} = n^1 = n$
- $f(n) = \Theta(n) = \Theta(n^{\log_b a})$ (Case 2)

$$\boxed{T(n) = \Theta(n \log n)}$$

### (2) $T(n) = 3T(n/3) + n \log n$

**Method:** Master Theorem with $a = 3$, $b = 3$, $f(n) = n \log n$

- $n^{\log_b a} = n^{\log_3 3} = n$
- $f(n) = n \log n > \Theta(n)$ (not equal, verify regularity)
- Regularity: $3f(n/3) = 3 \cdot \frac{n}{3} \log(n/3) = n \log(n/3) \leq c \cdot n \log n$ for $c < 1$ ✓

$$\boxed{T(n) = \Theta(n \log n)}$$

### (3) $T(n) = 2T(n/\sqrt{2}) + n$

**Method:** Substitution with $m = \log_{\sqrt{2}} n$, so $n = (\sqrt{2})^m$

- Let $S(m) = T((\sqrt{2})^m)$, then $S(m) = 2S(m-1) + (\sqrt{2})^m$
- Solve: $S(m) = 2^m S(0) + (\sqrt{2})^m (2^0 + 2^1 + \cdots + 2^{m-1})$
- $= 2^m \cdot \text{const} + (\sqrt{2})^m (2^m - 1)$
- $\approx 2^m + 2^m = 2^{m+1}$
- Since $2^m = n^{\log_{\sqrt{2}} 2} = n^2$

$$\boxed{T(n) = \Theta(n^2)}$$

### (4) $T(n) = 4T(n/2) + n^2$

**Method:** Master Theorem with $a = 4$, $b = 2$, $f(n) = n^2$

- $n^{\log_b a} = n^{\log_2 4} = n^2$
- $f(n) = \Theta(n^2) = \Theta(n^{\log_b a})$ (Case 2)

$$\boxed{T(n) = \Theta(n^2 \log n)}$$

---

# Problem 4: Algorithm Tracing

## Dijkstra Algorithm

### Graph

Edges: $S \to A: 3$, $S \to B: 6$, $A \to C: 4$, $B \to C: 2$, $C \to D: 1$, $A \to D: 8$

### Trace Table

| Iteration | Extracted Vertex | Distance Update | Distance Array |
|---:|---|---|---|
| Initial | — | — | $S=0, A=\infty, B=\infty, C=\infty, D=\infty$ |
| 1 | $S$ | Relax $S \to A$, $S \to B$ | $S=0, A=3, B=6, C=\infty, D=\infty$ |
| 2 | $A$ | Relax $A \to C$, $A \to D$ | $S=0, A=3, B=6, C=7, D=11$ |
| 3 | $B$ | Relax $B \to C$ (no update) | $S=0, A=3, B=6, C=7, D=11$ |
| 4 | $C$ | Relax $C \to D$ | $S=0, A=3, B=6, C=7, D=8$ |
| 5 | $D$ | No outgoing edges | $S=0, A=3, B=6, C=7, D=8$ |

### Final Distance Table

| Vertex | Distance |
|---:|---:|
| $S$ | 0 |
| $A$ | 3 |
| $B$ | 6 |
| $C$ | 7 |
| $D$ | 8 |

---

## Maximum Flow Trace (Edmonds–Karp)

### Graph

Edges: $s \to a: 10$, $s \to b: 5$, $a \to c: 4$, $a \to b: 2$, $b \to d: 8$, $c \to t: 10$, $d \to c: 6$, $d \to t: 7$

### BFS Iteration 1

**Layers:**
- Layer 0: $\{s\}$
- Layer 1: $\{a, b\}$
- Layer 2: $\{c, d\}$
- Layer 3: $\{t\}$

**Augmenting path:** $s \to a \to c \to t$

**Bottleneck:** $\min(10, 4, 10) = 4$

**Flow sent:** 4 units

**Updated residual capacities:**
- $s \to a$: $10 - 4 = 6$ (reverse: $a \to s: 4$)
- $a \to c$: $4 - 4 = 0$ (reverse: $c \to a: 4$)
- $c \to t$: $10 - 4 = 6$ (reverse: $t \to c: 4$)

### BFS Iteration 2

**Layers (from updated residual):**
- Layer 0: $\{s\}$
- Layer 1: $\{a, b\}$
- Layer 2: $\{d\}$
- Layer 3: $\{t\}$

**Augmenting path:** $s \to b \to d \to t$

**Bottleneck:** $\min(5, 8, 7) = 5$

**Flow sent:** 5 units

**Total flow after 2 iterations:** $4 + 5 = 9$ units

---

# Problem 5: Power Grid Minimum Spanning Tree

## 1. Diagram

**Given edges with costs:**

| Edge | Cost |
|---:|---:|
| $1 - 2$ | 3 |
| $1 - 3$ | 2 |
| $2 - 3$ | 4 |
| $2 - 4$ | 6 |
| $3 - 4$ | 1 |
| $3 - 5$ | 5 |
| $4 - 6$ | 2 |
| $5 - 6$ | 3 |
| $5 - 7$ | 4 |
| $6 - 7$ | 1 |

### Prim's Algorithm Trace (starting from vertex 1)

| Step | Extracted | Edges Added | MST Cost | Active Candidates |
|---:|---:|---|---:|---|
| — | — | — | 0 | $(1-2):3, (1-3):2$ |
| 1 | 1 | $(1-3):2$ | 2 | $(1-2):3, (3-4):1, (3-5):5$ |
| 2 | 3 | $(3-4):1$ | 3 | $(1-2):3, (4-6):2, (3-5):5$ |
| 3 | 4 | $(4-6):2$ | 5 | $(1-2):3, (6-7):1, (3-5):5$ |
| 4 | 6 | $(6-7):1$ | 6 | $(1-2):3, (5-7):4, (3-5):5$ |
| 5 | 7 | $(1-2):3$ | 9 | $(3-5):5, (5-6):3$ |
| 6 | 2 | $(3-5):5$ | 14 | — |
| 7 | 5 | — | 14 | All vertices in MST |

### MST Edges in Order

$$\boxed{(1-3):2, (3-4):1, (4-6):2, (6-7):1, (1-2):3, (3-5):5}$$

**Total MST Cost:** $2 + 1 + 2 + 1 + 3 + 5 = \boxed{14}$

## 2. C++ Prim's Step Function

```cpp
void prim_step(int V) {
    // Find the minimum key vertex not in MST
    int u = -1;
    int minKey = INT_MAX;
    
    for (int i = 0; i < V; i++) {
        if (!inMST[i] && key[i] < minKey) {
            minKey = key[i];
            u = i;
        }
    }
    
    if (u == -1) return;
    
    // Mark u as in MST
    inMST[u] = true;
    
    // Update key values and parents for all neighbors of u
    for (Edge* edge = G[u]; edge != nullptr; edge = edge->next) {
        int v = edge->v;
        int w = edge->w;
        
        if (!inMST[v] && w < key[v]) {
            key[v] = w;
            parent[v] = u;
        }
    }
}
```

## 3. Complexity Analysis

### (i) Time Complexity of Prim's Algorithm

**Adjacency matrix + linear scan:**
$$\boxed{\Theta(V^2)}$$
- Extract minimum: $O(V)$ per iteration, $V$ iterations
- Relax neighbors: $O(V)$ per iteration
- Total: $V \times (V + V) = \Theta(V^2)$

**Adjacency list + binary heap:**
$$\boxed{\Theta((V + E) \log V)}$$
- Extract minimum: $O(\log V)$ per vertex
- Decrease-key: $O(\log V)$ per edge
- Total: $O(V \log V + E \log V)$

### (ii) Which is more appropriate for dense graphs?

For a dense graph where $E \approx V^2$:
- Matrix + linear scan: $\Theta(V^2)$
- List + heap: $\Theta((V + V^2) \log V) = \Theta(V^2 \log V)$

**Answer: Adjacency matrix + linear scan is more appropriate.**

**Reason:** Since $\Theta(V^2) < \Theta(V^2 \log V)$, the simpler linear scan for the minimum key is faster than the overhead of heap operations on a dense graph.

## 4. Discussion Questions

### (i) Can MST change if edge weight (not in MST) increases?

**Answer: No**

**Explanation:** If an edge is not in the MST, increasing its weight only makes it less attractive. The MST was optimal before (by the MST property); increasing a non-MST edge's weight does not make it more competitive for inclusion in a new MST.

### (ii) Can MST change if edge weight (not in MST) decreases?

**Answer: Yes**

**Example:** Consider three vertices with:
- $(1-2): 5$ (in MST)
- $(1-3): 5$ (in MST)  
- $(2-3): 10$ (not in MST)

**Original MST:** edges $(1-2)$ and $(1-3)$, cost = 10

If we decrease $(2-3)$ from 10 to 2:

**New MST:** edges $(1-2)$ or $(1-3)$ and $(2-3)$, cost = 7

**Explanation:** A decreased non-MST edge may become attractive enough to include in the MST by replacing a heavier edge.

---

# Problem 6: Climbing Stairs Dynamic Programming

## 1. Computation of ways(n)

Let $\text{ways}(n)$ be the number of different ways to reach step $n$ from step 0, taking 1 or 2 steps at a time.

| $n$ | Enumeration | ways$(n)$ |
|---:|---|---:|
| 0 | (starting position) | 1 |
| 1 | $[1]$ | 1 |
| 2 | $[1,1], [2]$ | 2 |
| 3 | $[1,1,1], [1,2], [2,1]$ | 3 |
| 4 | $[1,1,1,1], [1,1,2], [1,2,1], [2,1,1], [2,2]$ | 5 |
| 5 | $[1,1,1,1,1], [1,1,1,2], [1,1,2,1], [1,2,1,1], [2,1,1,1], [1,2,2], [2,1,2], [2,2,1]$ | 8 |

**Summary Table:**

$$\begin{array}{c|c|c|c|c|c|c}
n & 0 & 1 & 2 & 3 & 4 & 5 \\
\hline
\text{ways}(n) & 1 & 1 & 2 & 3 & 5 & 8
\end{array}$$

## 2. Bottom-Up Dynamic Programming Function

```cpp
int ways(int n) {
    if (n == 0 || n == 1) {
        return 1;
    }
    
    int dp[n + 1];
    dp[0] = 1;
    dp[1] = 1;
    
    for (int i = 2; i <= n; i++) {
        dp[i] = dp[i - 1] + dp[i - 2];
    }
    
    return dp[n];
}
```

**Space-optimized version (O(1) space):**

```cpp
int ways(int n) {
    if (n == 0 || n == 1) {
        return 1;
    }
    
    int prev2 = 1;
    int prev1 = 1;
    int curr;
    
    for (int i = 2; i <= n; i++) {
        curr = prev1 + prev2;
        prev2 = prev1;
        prev1 = curr;
    }
    
    return curr;
}
```

## 3. Complexity Analysis

### Array-based DP:

- **Time Complexity:** $\boxed{\Theta(n)}$ – compute $n+1$ values, each in $O(1)$ time
- **Space Complexity:** $\boxed{\Theta(n)}$ – store $n+1$ values in array

### Space-Optimized Version:

- **Time Complexity:** $\boxed{\Theta(n)}$ – same loop structure
- **Space Complexity:** $\boxed{O(1)}$ – only three variables needed regardless of $n$

## 4. Discussion Questions

### (i) Why does this problem have optimal substructure and overlapping subproblems?

**Optimal Substructure:** To reach step $n$ optimally, we must have optimally solved how to reach step $n-1$ or $n-2$:
$$\text{ways}(n) = \text{ways}(n-1) + \text{ways}(n-2)$$
The optimal solution depends on optimal solutions to smaller subproblems.

**Overlapping Subproblems:** Computing $\text{ways}(n)$ requires $\text{ways}(n-1)$ and $\text{ways}(n-2)$. But $\text{ways}(n-1)$ also needs $\text{ways}(n-2)$. The same subproblems recur multiple times. Bottom-up DP avoids recomputation by storing results.

### (ii) Recurrence Relation for ways(n)

**Base cases:**
$$\text{ways}(0) = 1, \quad \text{ways}(1) = 1$$

**Recurrence:**
$$\text{ways}(n) = \text{ways}(n-1) + \text{ways}(n-2) \quad \text{for } n \geq 2$$

**Intuition:** To reach step $n$, you must come from either step $n-1$ (take 1 step) or step $n-2$ (take 2 steps).

### (iii) Modification for steps of size 1, 2, or 3

If steps can be of size 1, 2, or 3:

**Base cases:**
$$\text{ways}(0) = 1, \quad \text{ways}(1) = 1, \quad \text{ways}(2) = 2, \quad \text{ways}(3) = 4$$

**Recurrence:**
$$\text{ways}(n) = \text{ways}(n-1) + \text{ways}(n-2) + \text{ways}(n-3) \quad \text{for } n \geq 3$$

**Explanation:** At step $n$, you could have come from $n-1$ (take 1 step), $n-2$ (take 2 steps), or $n-3$ (take 3 steps). The total is the sum of ways to reach all three predecessors.

---

# Problem 7: Shortest Path with Constraints

## 1. Path Analysis

### Graph Setup

**Vertices:** $\{S, A, B, C, D, E, F, G, H, T\}$

**Edge list:** 20 directed edges, each with (travel time, toll status)

### (i) Unconstrained Shortest-Time Path

Using Dijkstra without toll constraint:

**Shortest distances from S:**
- $S$: 0
- $A$: 2 (via $S \to A$)
- $B$: 1 (via $S \to B$, toll)
- $D$: 2 (via $S \to B \to D$, tolls)
- $G$: 3 (via $S \to B \to D \to G$, tolls)
- $T$: 4 (via $S \to B \to D \to G \to T$)

**Path:** $S \to B \to D \to G \to T$

**Total time:** $1 + 1 + 1 + 1 = 4$

**Toll edges used:** 2 (both $S \to B$ and $B \to D$ are tolls)

### (ii) Constrained Shortest Path (at most K=1 toll)

Feasible paths with time cost:

| Path | Time | Tolls | Feasible |
|---|---:|:---:|:---:|
| $S \to A \to C \to F \to T$ | $2+2+1+3=8$ | 1 (C→F) | ✓ |
| $S \to A \to C \to E \to H \to T$ | $2+2+2+2+2=10$ | 0 | ✓ |
| $S \to A \to D \to F \to T$ | $2+5+2+3=12$ | 0 | ✓ |
| $S \to B \to C \to F \to T$ | $1+3+1+3=8$ | 2 (S→B, C→F) | ✗ |
| $S \to B \to D \to G \to T$ | $1+1+1+1=4$ | 2 (S→B, B→D) | ✗ |

**Best feasible path:** $S \to A \to C \to F \to T$

**Total time:** $2 + 2 + 1 + 3 = \boxed{8}$

**Toll edges used:** $\boxed{1}$ (edge $C \to F$)

## 2. C++ State-Expanded Dijkstra Relaxation

```cpp
void relax_state(int u, int used, Edge* e) {
    int v = e->v;
    int time = e->time;
    bool toll = e->toll;
    
    int new_used = used + (toll ? 1 : 0);
    
    if (new_used <= K) {
        int new_dist = dist[u][used] + time;
        
        if (new_dist < dist[v][new_used]) {
            dist[v][new_used] = new_dist;
            // Push (new_dist, v, new_used) onto the priority queue
        }
    }
}
```

**Logic:**
- Compute new toll count: $\text{new\_used} = \text{used} + (e \text{ is toll} ? 1 : 0)$
- If toll budget not exceeded ($\text{new\_used} \leq K$), update the distance
- Push new state to priority queue if improvement found

## 3. Complexity Analysis

### (i) Number of States

Each state is a pair $(\text{node}, \text{used\_tolls})$ where:
- node $\in [0, V-1]$ (V choices)
- used_tolls $\in [0, K]$ (K+1 choices)

$$\boxed{V \times (K + 1) = \Theta(V \cdot K)}$$

For this problem: $10 \times 2 = 20$ states.

### (ii) Asymptotic Running Time

Using a binary heap for the priority queue:

- Extract minimum: $O(\log(VK))$ per state, $V(K+1)$ extractions = $O(VK \log(VK))$
- Decrease-key: $O(\log(VK))$ per edge, $E$ edges from each of $V(K+1)$ states
- Total edge operations: $O(EK \log(VK))$

$$\boxed{T = \Theta(EK \log(VK))}$$

Alternatively expressed as: $\Theta(EK(\log V + \log K))$

### (iii) Comparison to Standard Dijkstra

| Algorithm | Complexity |
|---|---:|
| Standard Dijkstra | $\Theta((V + E) \log V)$ |
| State-Expanded Dijkstra | $\Theta(EK \log(VK))$ |

**Analysis:**

- **If $K = O(1)$ (constant):** $\Theta(EK \log(VK)) = \Theta(E \log V)$, essentially same as standard
- **If $K = \Theta(V)$:** $\Theta(EV \log(V^2)) = \Theta(EV \log V)$, worse by factor of $V$
- **For small constant $K$:** overhead is minimal; practical choice for most applications

## 4. Discussion Questions

### (i) Why can't we simply add a penalty to toll edges?

**Problem:** A penalty enforces a **cost constraint**, not a **count constraint**.

**Example:** Suppose we penalize toll edges by adding 1000 to their time cost:
- Path 1: 5 free edges, total cost = 50
- Path 2: 2 toll edges (original time 10 each) + penalties (2000 total) = 2020 total cost
- Path 3: 3 toll edges (original time 5 each) + penalties (3000 total) = 3015 total cost

A large penalty forces the algorithm to prefer free paths, but it cannot enforce "at most K tolls" without knowing the structure. If tolls are advantageous despite the penalty, the algorithm may still use more than K tolls.

**Solution:** State-expanded DP/Dijkstra tracks the **count** of tolls explicitly, enforcing the hard constraint.

### (ii) Condition for toll constraint to become irrelevant

**Condition:** The shortest path using 0 tolls has cost less than or equal to any path using 1 or more tolls.

**More formally:** If $\text{dist}(S, T, \text{tolls}=0) \leq \text{dist}(S, T, \text{tolls}=k)$ for all $k \geq 1$, then the constraint is irrelevant.

**Example:** If all toll edges are significantly slower than free alternatives, the optimal path naturally avoids tolls without needing the constraint.

### (iii) Generalization to toll budget constraint

If the driver has a toll **budget** (e.g., total toll cost $\leq \$B$):

**New state:** $(u, \text{toll\_spent})$ where $\text{toll\_spent} \in [0, B]$

**Dijkstra on expanded state space:**

```cpp
void relax_state_budget(int u, int toll_spent, Edge* e) {
    int v = e->v;
    int time = e->time;
    int toll_cost = e->toll_cost;  // Cost if toll edge, 0 if free
    
    int new_toll_spent = toll_spent + toll_cost;
    
    if (new_toll_spent <= B) {
        int new_dist = dist[u][toll_spent] + time;
        
        if (new_dist < dist[v][new_toll_spent]) {
            dist[v][new_toll_spent] = new_dist;
            // Push (new_dist, v, new_toll_spent) onto priority queue
        }
    }
}
```

**Complexity:** $\Theta(EB \log(VB))$ if budget discretized to integer cents.

**Challenge:** If budget is continuous or very large, the state space explodes. Alternative approaches might use DP with 2D states or Lagrangian relaxation.

---



## Dijkstra Algorithm

### Graph

Edges: $S \to A: 3$, $S \to B: 6$, $A \to C: 4$, $B \to C: 2$, $C \to D: 1$, $A \to D: 8$

### Trace Table

| Iteration | Extracted Vertex | Distance Update | Distance Array |
|---:|---|---|---|
| Initial | — | — | $S=0, A=\infty, B=\infty, C=\infty, D=\infty$ |
| 1 | $S$ | Relax $S \to A$, $S \to B$ | $S=0, A=3, B=6, C=\infty, D=\infty$ |
| 2 | $A$ | Relax $A \to C$, $A \to D$ | $S=0, A=3, B=6, C=7, D=11$ |
| 3 | $B$ | Relax $B \to C$ (no update) | $S=0, A=3, B=6, C=7, D=11$ |
| 4 | $C$ | Relax $C \to D$ | $S=0, A=3, B=6, C=7, D=8$ |
| 5 | $D$ | No outgoing edges | $S=0, A=3, B=6, C=7, D=8$ |

### Final Distance Table

| Vertex | Distance |
|---:|---:|
| $S$ | 0 |
| $A$ | 3 |
| $B$ | 6 |
| $C$ | 7 |
| $D$ | 8 |

---

## Maximum Flow Trace (Edmonds–Karp)

### Graph

Edges: $s \to a: 10$, $s \to b: 5$, $a \to c: 4$, $a \to b: 2$, $b \to d: 8$, $c \to t: 10$, $d \to c: 6$, $d \to t: 7$

### BFS Iteration 1

**Layers:**
- Layer 0: $\{s\}$
- Layer 1: $\{a, b\}$
- Layer 2: $\{c, d\}$
- Layer 3: $\{t\}$

**Augmenting path:** $s \to a \to c \to t$

**Bottleneck:** $\min(10, 4, 10) = 4$

**Flow sent:** 4 units

**Updated residual capacities:**
- $s \to a$: $10 - 4 = 6$ (reverse: $a \to s: 4$)
- $a \to c$: $4 - 4 = 0$ (reverse: $c \to a: 4$)
- $c \to t$: $10 - 4 = 6$ (reverse: $t \to c: 4$)

### BFS Iteration 2

**Layers (from updated residual):**
- Layer 0: $\{s\}$
- Layer 1: $\{a, b\}$
- Layer 2: $\{d\}$
- Layer 3: $\{t\}$

**Augmenting path:** $s \to b \to d \to t$

**Bottleneck:** $\min(5, 8, 7) = 5$

**Flow sent:** 5 units

**Total flow after 2 iterations:** $4 + 5 = 9$ units

---

