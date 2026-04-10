#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <climits>
#include <set>

using namespace std;

struct ILCell {
    int     key;
    ILCell* next;
    ILCell(int k) : key(k), next(nullptr) {}
};

struct Node {
    int     ckey;
    int     rank;
    ILCell* il;
    ILCell* il_tail;
    Node*   next;
    Node*   child;
    Node() : ckey(0), rank(0), il(nullptr), il_tail(nullptr),
             next(nullptr), child(nullptr) {}
};

struct Head {
    Node*  queue;
    Head*  next;
    Head*  prev;
    Head*  suffix_min;
    int    rank;
    Head() : queue(nullptr), next(nullptr), prev(nullptr),
             suffix_min(nullptr), rank(0) {}
};


static Head* header      = nullptr;
static Head* tail        = nullptr;
static int   r_param     = 0;
static int   paso_actual = 0;

static constexpr int INFTY = INT_MAX;

static const string DOT_EXE = "C:\\Progra~1\\Graphviz\\bin\\dot.exe";
static const string CARPETA  = "C:\\Users\\ASUS\\Desktop\\soft_heap_viz\\";


void init_soft_heap(int r);
void insert(int newkey);
int  deletemin();
bool heap_empty();
void destroy_soft_heap();
void exportar_graphviz(const string& etiqueta);

static Head* new_head() { return new Head(); }
static Node* new_node() { return new Node(); }

static void free_node_tree(Node* v) {
    if (!v) return;
    ILCell* il = v->il;
    while (il) {
        ILCell* tmp = il->next;
        delete il;
        il = tmp;
    }
    free_node_tree(v->child);
    free_node_tree(v->next);
    delete v;
}

static set<Node*> sift_visited;
static set<Node*> visitados;

static string id_nodo(const void* ptr) {
    ostringstream ss;
    ss << "n" << ptr;
    return ss.str();
}

static string items_a_string(ILCell* il) {
    if (!il) return "IL:[]";
    string s = "IL:[";
    set<ILCell*> vistos;
    int count = 0;
    for (ILCell* c = il; c && count < 1000; c = c->next) {
        if (vistos.count(c)) {
            s += "...CICLO!";
            break;
        }
        vistos.insert(c);
        s += to_string(c->key);
        if (c->next) s += ",";
        count++;
    }
    return s + "]";
}

static int nodos_escritos = 0;
static const int MAX_NODOS = 500;

static void escribir_nodos(ofstream& f, Node* v, int qidx, int prof = 0) {
    if (!v) return;
    if (prof > 30) return;
    if (nodos_escritos >= MAX_NODOS) return;
    if (visitados.count(v)) return;
    if (v->rank < 0 || v->rank > 64) return;

    visitados.insert(v);
    nodos_escritos++;

    static const char* colores[] = {
        "#AED6F1","#A9DFBF","#F9E79F","#F1948A",
        "#C39BD3","#FAD7A0","#A2D9CE","#D2B4DE"
    };


    bool corrompido = false;
    if (!v->il) {
        corrompido = (v->ckey != INFTY);
    } else {
        for (ILCell* c = v->il; c; c = c->next) {
            if (v->ckey < c->key) { corrompido = true; break; }
        }
    }

    string label;
    if (v->ckey == INFTY)  label = "ckey:INF";
    else if (corrompido)   label = "{CORROMPIDO\\nckey:" + to_string(v->ckey) + "}";
    else                   label = "ckey:" + to_string(v->ckey);
    label += "\\nrank:" + to_string(v->rank);
    label += "\\n" + items_a_string(v->il);

    f << "    " << id_nodo(v)
      << " [label=\"" << label << "\", style=filled"
      << ", fillcolor=\"" << colores[qidx % 8] << "\""
      << ", shape=box, fontname=\"Courier\", fontsize=10";
    if (corrompido && v->ckey != INFTY) f << ", color=red, penwidth=2";
    f << "];\n";

    if (v->child) {
        f << "    " << id_nodo(v) << " -> " << id_nodo(v->child)
          << " [label=\" child\", style=solid, color=black];\n";
        escribir_nodos(f, v->child, qidx, prof + 1);
    }

    if (v->next && v->next->rank >= 0 && v->next->rank < v->rank) {
        f << "    " << id_nodo(v) << " -> " << id_nodo(v->next)
          << " [label=\" next\", style=dashed, color=gray];\n";
        escribir_nodos(f, v->next, qidx, prof + 1);
    }
}

void exportar_graphviz(const string& etiqueta) {
    paso_actual++;
    visitados.clear();
    nodos_escritos = 0;

    ostringstream nombre;
    nombre << "paso_";
    if      (paso_actual < 10)  nombre << "00";
    else if (paso_actual < 100) nombre << "0";
    nombre << paso_actual << "_" << etiqueta;

    string dot = CARPETA + nombre.str() + ".dot";
    string png = CARPETA + nombre.str() + ".png";

    ofstream f(dot);
    if (!f.is_open()) { cerr << "Error abriendo " << dot << "\n"; return; }

    f << "digraph SoftHeap {\n";
    f << "    graph [label=\"Soft Heap — Paso " << paso_actual << ": " << etiqueta << "\""
      << ", labelloc=t, fontsize=14, fontname=\"Arial\", bgcolor=white, rankdir=TB];\n";
    f << "    node [fontname=\"Courier\", fontsize=10];\n";
    f << "    edge [fontname=\"Arial\", fontsize=9];\n\n";

    if (!header || !tail || header->next == tail) {
        f << "    vacio [label=\"(heap vacío)\", shape=plaintext];\n}\n";
        f.close();
        system((DOT_EXE + " -Tpng " + dot + " -o " + png).c_str());
        cout << "  -> Generado: " << png << "\n";
        return;
    }

    Head* min_global = (header->next && header->next != tail)
                       ? header->next->suffix_min : nullptr;

    int qidx = 0;
    for (Head* h = header->next; h && h != tail; h = h->next, qidx++) {
        if (!h->queue) continue;
        bool es_min = (min_global == h);

        f << "    subgraph cluster_q" << qidx << " {\n";
        f << "        label=\"Queue rank=" << h->rank << "\";\n";
        f << "        style=rounded; color=navy;\n";
        f << "        bgcolor=\"" << (es_min ? "#FFFDE7" : "#F8F9FA") << "\";\n";
        escribir_nodos(f, h->queue, qidx);
        if (es_min)
            f << "        min_label_" << qidx
              << " [label=\"★ MIN GLOBAL\", shape=plaintext, fontcolor=red, fontsize=11];\n";
        f << "    }\n\n";
    }

    f << "    subgraph cluster_leyenda {\n"
      << "        label=\"Leyenda\"; style=dotted; color=gray;\n"
      << "        ley1 [label=\"Nodo normal\", style=filled, fillcolor=\"#AED6F1\","
         " shape=box, fontname=Courier, fontsize=9];\n"
      << "        ley2 [label=\"ckey CORROMPIDO\", style=filled, fillcolor=\"#AED6F1\","
         " shape=box, color=red, penwidth=2, fontname=Courier, fontsize=9];\n"
      << "        ley3 [label=\"── child\", shape=plaintext, fontsize=9];\n"
      << "        ley4 [label=\"- - next\", shape=plaintext, fontsize=9];\n"
      << "    }\n}\n";
    f.close();

    int res = system((DOT_EXE + " -Tpng " + dot + " -o " + png).c_str());
    if (res == 0) cout << "  -> Generado: " << png << "\n";
    else          cerr << "  -> Error Graphviz\n";
}

void init_soft_heap(int r) {
    r_param      = r;
    header       = new_head();
    tail         = new_head();
    tail->rank   = INFTY;
    header->next = tail;  tail->prev   = header;
    header->prev = nullptr; tail->next = nullptr;
    header->suffix_min = nullptr; tail->suffix_min = nullptr;
}

static void fix_minlist(Head* h) {
    Head* m = (h->next == tail) ? h : h->next->suffix_min;
    while (h != header) {
        if (h->queue->ckey < m->queue->ckey) m = h;
        h->suffix_min = m;
        h = h->prev;
    }
}

static Node* sift(Node* v, int profundidad = 0) {
    if (sift_visited.count(v)) {
        cout << "[WARN] sift detectó ciclo: nodo " << (void*)v << " ya visitado en cadena\n";
        return v;
    }
    if (profundidad > 100) {
        cout << "[ERROR] sift profundidad > 100 en nodo " << (void*)v << ", aborting\n";
        return v;
    }
    
    sift_visited.insert(v);
    
    v->il = nullptr; 
    v->il_tail = nullptr;

    if (!v->next && !v->child) {
        v->ckey = INFTY;
        sift_visited.erase(v);
        return v;
    }

    if (!v->next) {
        v->ckey = INFTY;
        sift_visited.erase(v);
        return v;
    }
    
    if (!v->child) {
        Node* temp = v->next;
        if (temp == v) {
            cout << "[ERROR] Ciclo directo: v->next == v en nodo " << (void*)v << "\n";
            v->next = nullptr;
            v->ckey = INFTY;
            sift_visited.erase(v);
            return v;
        }
        
        sift(v->next, profundidad + 1);
        v->il      = v->next->il;
        v->il_tail = v->next->il_tail;
        v->ckey    = v->next->ckey;
        sift_visited.erase(v);
        return v;
    }

    Node* next_backup = v->next;
    sift(v->next, profundidad + 1);
    
    if (!v->next) {
        v->next = next_backup;
    }

    if (v->next && v->child && v->next->ckey > v->child->ckey) {
        Node* t = v->child; 
        v->child = v->next; 
        v->next = t;
    }
    
    v->il      = v->next ? v->next->il : nullptr;
    v->il_tail = v->next ? v->next->il_tail : nullptr;
    v->ckey    = v->next ? v->next->ckey : INFTY;

    if (v->rank > r_param &&
        (v->rank % 2 == 1 || (v->child && v->child->rank < v->rank - 1)))
    {
        if (v->next && v->next != next_backup) {
            cout << "[WARN] v->next cambió durante sift, potencial ciclo\n";
        } else if (v->next) {
            sift(v->next, profundidad + 1);
            if (v->next && v->child && v->next->ckey > v->child->ckey) {
                Node* t = v->child; 
                v->child = v->next; 
                v->next = t;
            }
            if (v->next && v->next->ckey < INFTY && v->next->il) {
                if (!v->il) {
                    v->il      = v->next->il;
                    v->il_tail = v->next->il_tail;
                } else if (v->il_tail) {
                    v->il_tail->next = v->next->il;
                    v->il_tail       = v->next->il_tail;
                }
                v->ckey = v->next->ckey;
            }
        }
    }


    if (v->child && v->child->ckey == INFTY) {
        if (v->next && v->next->ckey == INFTY) {
            v->child = nullptr;
            v->next  = nullptr;
        } else if (v->next) {
            v->child = v->next->child;
            v->next  = v->next->next;
        } else {
            v->child = nullptr;
        }
    }

    sift_visited.erase(v);
    return v;
}

static void meld_queue(Node* q) {
    Head* tohead = header->next;
    while (q->rank > tohead->rank) tohead = tohead->next;
    Head* prevhead = tohead->prev;

    Node* top, *bottom;
    while (q->rank == tohead->rank) {
        if (tohead->queue->ckey > q->ckey) { top = q; bottom = tohead->queue; }
        else                               { top = tohead->queue; bottom = q; }

        Node* nq    = new_node();
        nq->ckey    = top->ckey;
        nq->rank    = top->rank + 1;
        nq->child   = bottom;
        nq->next    = top;
        nq->il      = top->il;
        nq->il_tail = top->il_tail;
        q = nq; tohead = tohead->next;
    }

    Head* h = (prevhead->next == tohead) ? new_head() : prevhead->next;
    h->queue = q; h->rank = q->rank;
    h->prev = prevhead; h->next = tohead;
    prevhead->next = h; tohead->prev = h;
    fix_minlist(h);
}

void insert(int newkey) {
    ILCell* l = new ILCell(newkey);
    Node*   q = new_node();
    q->rank = 0; q->ckey = newkey;
    q->il = l; q->il_tail = l;
    meld_queue(q);
    exportar_graphviz("insert_" + to_string(newkey));
}

int deletemin() {
    if (header->next == tail) return INFTY;
    Head* h = header->next->suffix_min;
    if (!h || h == tail || !h->queue) return INFTY;

    sift_visited.clear();

    int guard = 0;
    while (h->queue->il == nullptr) {
        guard++;
        if (guard > 200) {
            cout << "[DEBUG] bucle infinito detectado en deletemin\n";
            cout << "  h->rank=" << h->rank << " h->queue->ckey=" << h->queue->ckey << "\n";
            cout << "  h->queue->child=" << h->queue->child << " h->queue->next=" << h->queue->next << "\n";
            if (h->queue->next)
                cout << "  next->rank=" << h->queue->next->rank << " next->ckey=" << h->queue->next->ckey << "\n";
            if (h->queue->child)
                cout << "  child->rank=" << h->queue->child->rank << " child->ckey=" << h->queue->child->ckey << "\n";
            return INFTY;
        }
        int childcount = 0;
        for (Node* t = h->queue; t->next && t->next->rank < h->rank; t = t->next)
            childcount++;

        if (childcount < h->rank / 2) {
            Head* prev_h = h->prev;
            prev_h->next = h->next;
            h->next->prev = prev_h;
            fix_minlist(prev_h);
            Node* root_q = h->queue;
            delete h; h = nullptr;
            Node* t = root_q;
            while (t) {
                Node* sig = (t->next && t->next->rank < root_q->rank) ? t->next : nullptr;
                if (t->child) meld_queue(t->child);
                t = sig;
            }
            if (header->next == tail) return INFTY;
            h = header->next->suffix_min;
            if (!h || h == tail) return INFTY;
            sift_visited.clear();
        } else {
            sift_visited.clear();
            sift(h->queue);
            fix_minlist(h);
            if (!h->queue->il) {
                if (header->next == tail) return INFTY;
                h = header->next->suffix_min;
                if (!h || h == tail) return INFTY;
            }
        }
    }

    if (!h || h == tail || !h->queue || !h->queue->il) return INFTY;

    int min_key = h->queue->il->key;

    exportar_graphviz("deletemin_ret_" + to_string(min_key));

    ILCell* old = h->queue->il;
    h->queue->il = old->next;
    if (!h->queue->il) {
        h->queue->il_tail = nullptr;
        sift_visited.clear();
        sift(h->queue);
        if (h->queue->il == nullptr && h->queue->ckey == INFTY) {
            Head* prev_h = h->prev;
            prev_h->next = h->next;
            h->next->prev = prev_h;
            fix_minlist(prev_h);
            free_node_tree(h->queue);
            delete h;
        } else {
            fix_minlist(h);
        }
    }
    delete old;
    sift_visited.clear();

    return min_key;
}

bool heap_empty() { return header->next == tail; }

void destroy_soft_heap() {
    for (Head* h = header->next; h != tail; ) {
        Head* nh = h->next;
        free_node_tree(h->queue);
        delete h;
        h = nh;
    }
    delete header; delete tail;
    header = tail = nullptr;
}


static int compute_r_parameter(int n) {
    if (n <= 1) return 2;
    
    int log2n = 0;
    int temp = n;
    while (temp > 1) {
        temp /= 2;
        log2n++;
    }
    
    int r = log2n + 2;
    
    if (r < 4) r = 4;
    
    return r;
}

int main() {
    system("mkdir C:\\Users\\ASUS\\Desktop\\soft_heap_viz 2>nul");

    int num_elements = 16;
    int r = compute_r_parameter(num_elements);

    init_soft_heap(r);
    cout << "=== Soft Heap con Graphviz ===\n";
    cout << "Numero de elementos: " << num_elements << "\n";
    cout << "Parametro r calculado: " << r << " (formula: log2(n) + 2)\n";
    cout << "Car-pooling activo desde rank > " << r << "\n";
    cout << "Imagenes en: " << CARPETA << "\n\n";


    cout << "--- Inserciones ---\n";
    for (int k : {10, 4, 7, 1, 9, 3, 6, 8, 2}) {
        cout << "insert(" << k << ")\n";
        insert(k);
    }

    cout << "\n--- Vaciando ---\n";
    while (!heap_empty()) {
        int v = deletemin();
        if (v == INFTY) break;
        cout << "deletemin() = " << v << "\n";
    }

    cout << "\nListo.\n";
    destroy_soft_heap();
    return 0;
}