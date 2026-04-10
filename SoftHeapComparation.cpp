#include <iostream>
#include <cmath>
#include <limits>
#include <queue>
#include <vector>
#include <chrono>
#include <ctime>
#include <cstdlib>

using namespace std;

// =====================================================
// =================== CONFIG ===========================
// =====================================================

const double INF = numeric_limits<double>::infinity();

// =====================================================
// ============== ESTRUCTURA DEL NODO ===================
// =====================================================

struct SoftHeapNode {
    int vertex;            // id del nodo
    double key;            // clave

    SoftHeapNode* child;   // hijo izquierdo
    SoftHeapNode* next;    // siguiente hermano

    int rank;              // rango del árbol

    SoftHeapNode(int v, double k) {
        vertex = v;
        key = k;
        child = nullptr;
        next = nullptr;
        rank = 0;
    }
};

// =====================================================
// ==================== SOFT HEAP =======================
// =====================================================

class SoftHeap {
private:
    SoftHeapNode* head;
    double epsilon;

public:

    // =================================================
    // =============== CONSTRUCTOR ======================
    // =================================================
    SoftHeap(double eps = 0.1) {
        head = nullptr;
        epsilon = eps;
    }

    // =================================================
    // ================== INSERT ========================
    // =================================================
    void insert(int vertex, double key) {
        SoftHeap temp(epsilon);
        temp.head = new SoftHeapNode(vertex, key);
        meld(temp);
    }

    // =================================================
    // ================= FIND MIN =======================
    // =================================================
    SoftHeapNode* findMin() {
        if (!head) return nullptr;

        SoftHeapNode* curr = head;
        SoftHeapNode* minNode = head;

        while (curr) {
            if (curr->key < minNode->key) {
                minNode = curr;
            }
            curr = curr->next;
        }

        return minNode;
    }

    // =================================================
    // ================ EXTRACT MIN =====================
    // =================================================
    SoftHeapNode* extractMin() {
        if (!head) return nullptr;

        SoftHeapNode* prevMin = nullptr;
        SoftHeapNode* minNode = head;

        SoftHeapNode* prev = nullptr;
        SoftHeapNode* curr = head;

        while (curr) {
            if (curr->key < minNode->key) {
                minNode = curr;
                prevMin = prev;
            }
            prev = curr;
            curr = curr->next;
        }

        if (prevMin) {
            prevMin->next = minNode->next;
        } else {
            head = minNode->next;
        }

        // Crear heap con hijos
        SoftHeap childHeap(epsilon);
        childHeap.head = reverseList(minNode->child);

        // Meld con hijos
        meld(childHeap);

        // Aplicar corrupción (sift)
        if (head) {
            sift(head);
        }

        return minNode;
    }

    // =================================================
    // =================== MELD =========================
    // =================================================
    void meld(SoftHeap& other) {
        head = mergeLists(head, other.head);
        other.head = nullptr;

        if (!head) return;

        SoftHeapNode* curr = head;
        SoftHeapNode* prev = nullptr;
        SoftHeapNode* next = curr->next;

        while (next) {
            if (curr->rank == next->rank) {
                curr = link(curr, next);
                if (prev) prev->next = curr;
                else head = curr;

                next = curr->next;
            } else {
                prev = curr;
                curr = next;
                next = next->next;
            }
        }
    }

    // =================================================
    // =============== LINK (fusion árboles) ============
    // =================================================
    SoftHeapNode* link(SoftHeapNode* a, SoftHeapNode* b) {
        if (b->key < a->key) swap(a, b);

        b->next = a->child;
        a->child = b;
        a->rank++;

        return a;
    }

    // =================================================
    // ==================== SIFT ========================
    // =================================================
    void sift(SoftHeapNode* node) {
        if (!node || !node->child) return;

        // Subir el hijo con menor key
        SoftHeapNode* best = node->child;
        SoftHeapNode* curr = node->child;

        while (curr) {
            if (curr->key < best->key) {
                best = curr;
            }
            curr = curr->next;
        }

        // CORRUPCIÓN
        node->key = best->key;

        removeChild(node, best);

        if (best->child) {
            SoftHeapNode* temp = best->child;
            while (temp->next) temp = temp->next;
            temp->next = node->child;
            node->child = best->child;
        }
    }

    // =================================================
    // ============ REMOVE CHILD ========================
    // =================================================
    void removeChild(SoftHeapNode* parent, SoftHeapNode* target) {
        SoftHeapNode* curr = parent->child;
        SoftHeapNode* prev = nullptr;

        while (curr) {
            if (curr == target) {
                if (prev) prev->next = curr->next;
                else parent->child = curr->next;
                return;
            }
            prev = curr;
            curr = curr->next;
        }
    }

    // =================================================
    // ============ MERGE LISTS =========================
    // =================================================
    SoftHeapNode* mergeLists(SoftHeapNode* a, SoftHeapNode* b) {
        if (!a) return b;
        if (!b) return a;

        if (a->rank <= b->rank) {
            a->next = mergeLists(a->next, b);
            return a;
        } else {
            b->next = mergeLists(a, b->next);
            return b;
        }
    }

    // =================================================
    // ============ REVERSE LIST ========================
    // =================================================
    SoftHeapNode* reverseList(SoftHeapNode* node) {
        SoftHeapNode* prev = nullptr;
        SoftHeapNode* curr = node;

        while (curr) {
            SoftHeapNode* next = curr->next;
            curr->next = prev;
            prev = curr;
            curr = next;
        }

        return prev;
    }
};







// =====================================================
// =================== GRAFO ============================
// =====================================================

// Representación: lista de adyacencia
// graph[u] = lista de (v, peso)

typedef pair<int, double> Edge;
typedef vector<vector<Edge>> Graph;

// =====================================================
// ========= DIJKSTRA CON MIN HEAP (STL) =================
// =====================================================

vector<double> dijkstra_minheap(const Graph& graph, int source) {
    int n = graph.size();

    vector<double> dist(n, INF);
    dist[source] = 0;

    // Min heap
    priority_queue<
        pair<double, int>,
        vector<pair<double, int>>,
        greater<pair<double, int>>
    > pq;

    pq.push({0, source});

    while (!pq.empty()) {
        auto [current_dist, u] = pq.top();
        pq.pop();


        if (current_dist > dist[u]) continue;

        for (auto& edge : graph[u]) {
            int v = edge.first;
            double weight = edge.second;

            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                pq.push({dist[v], v});
            }
        }
    }

    return dist;
}

// =====================================================
// ======= DIJKSTRA CON SOFT HEAP ========================
// =====================================================

vector<double> dijkstra_softheap(const Graph& graph, int source) {
    int n = graph.size();

    vector<double> dist(n, INF);
    dist[source] = 0;

    SoftHeap sh(0.1);
    sh.insert(source, 0);

    while (true) {
        SoftHeapNode* node = sh.extractMin();

        if (!node) break;

        int u = node->vertex;
        double key = node->key;

        if (key != dist[u]) {
            delete node;
            continue;
        }

        for (auto& edge : graph[u]) {
            int v = edge.first;
            double weight = edge.second;

            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                sh.insert(v, dist[v]);
            }
        }

        delete node;
    }

    return dist;
}

// =====================================================
// ============ GENERADOR DE GRAFOS DENSOS ==============
// =====================================================

Graph generateDenseGraph(int n) {
    Graph graph(n);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i != j) {
                double weight = rand() % 100 + 1;
                graph[i].push_back({j, weight});
            }
        }
    }

    return graph;
}

// =====================================================
// ========= EXPERIMENTO (20 ITERACIONES) ===============
// =====================================================

void runExperiment(int n) {

    vector<double> times_minheap;
    vector<double> times_softheap;

    for (int i = 0; i < 10; i++) {

        cout << "\nIteracion " << i + 1 << ":\n";

        // Generar nuevo grafo denso
        Graph graph = generateDenseGraph(n);

        int source = 0;

        // ================= MIN HEAP =================
        auto start1 = chrono::high_resolution_clock::now();

        vector<double> dist1 = dijkstra_minheap(graph, source);

        auto end1 = chrono::high_resolution_clock::now();
        chrono::duration<double, milli> duration1 = end1 - start1;

        times_minheap.push_back(duration1.count());

        cout << "MinHeap tiempo: " << duration1.count() << " ms\n";

        // ================= SOFT HEAP =================
        auto start2 = chrono::high_resolution_clock::now();

        vector<double> dist2 = dijkstra_softheap(graph, source);

        auto end2 = chrono::high_resolution_clock::now();
        chrono::duration<double, milli> duration2 = end2 - start2;

        times_softheap.push_back(duration2.count());

        cout << "SoftHeap tiempo: " << duration2.count() << " ms\n";
    }

    // =================================================
    // ================= PROMEDIOS ======================
    // =================================================

    double sum1 = 0, sum2 = 0;

    for (int i = 0; i < 10; i++) {
        sum1 += times_minheap[i];
        sum2 += times_softheap[i];
    }

    double avg1 = sum1 / 10;
    double avg2 = sum2 / 10;

    cout << "\n================ RESULTADOS =================\n";
    cout << "Promedio MinHeap: " << avg1 << " ms\n";
    cout << "Promedio SoftHeap: " << avg2 << " ms\n";
}

// =====================================================
// ======================= MAIN =========================
// =====================================================

int main() {
    srand(time(NULL));
    cout << "=============================================\n";
    cout << "   EXPERIMENTO: DIJKSTRA (20 ITERACIONES)\n";
    cout << "   Comparacion: MinHeap vs SoftHeap\n";
    cout << "=============================================\n\n";

    int n = 50; // tamaño del grafo (puedes cambiarlo)

    cout << "Generando grafos densos de " << n << " nodos...\n";
    cout << "Ejecutando 10 iteraciones...\n";

    auto global_start = chrono::high_resolution_clock::now();

    runExperiment(n);

    auto global_end = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> total_time = global_end - global_start;

    cout << "\n=============================================\n";
    cout << "Tiempo total del experimento: "
         << total_time.count() << " ms\n";
    cout << "=============================================\n";

    return 0;
}