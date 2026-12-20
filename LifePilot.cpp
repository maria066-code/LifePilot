// =====================================================================
// LifePilot - A Smart Daily Life Manager (DSA Lab Final Project)
// COMSATS University Islamabad
// Group: Maria Bibi (SP25-BED-053), Dur-e-Shehwar Zahra (SP25-BED-119)
// Instructor: Ms. Manahil Khan
//
// Single-file version of the whole project. Standard C++11.
// Build:  g++ -std=c++11 -O2 -Wall -Wextra -o lifepilot LifePilot.cpp
// Run:    ./lifepilot      (Windows: lifepilot.exe)
//
// Contents:
//   Part 1  Data structures written from scratch (no STL containers)
//   Part 2  Time module   (tasks, dependency graph, calendar, Day Optimizer)
//   Part 3  Money module  (expenses, budget, segment tree, group settlement)
//   Part 4  Stress test   (benchmark)
//   Part 5  Application   (menus, undo/redo, search, file saving, reports)
// =====================================================================


// =====================================================================
// PART 1: DATA STRUCTURES (written from scratch, no STL containers)
// =====================================================================

// ds.h - Core data structures for LifePilot, all written from scratch.
// No STL containers are used (no vector, map, queue, stack, set ...).
// Only std::string is used for text.
#ifndef DS_H
#define DS_H

#include <string>
#include <cstdio>
using std::string;

// ---------------------------------------------------------------------
// Small text helpers
// ---------------------------------------------------------------------
inline string lowerStr(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

inline string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

// ---------------------------------------------------------------------
// DynArray : growable array (our own replacement for std::vector)
// ---------------------------------------------------------------------
template <class T>
class DynArray {
    T* a_;
    int n_, cap_;
    void grow() {
        int nc = cap_ ? cap_ * 2 : 8;
        T* b = new T[nc];
        for (int i = 0; i < n_; i++) b[i] = a_[i];
        delete[] a_;
        a_ = b;
        cap_ = nc;
    }
public:
    DynArray() : a_(0), n_(0), cap_(0) {}
    DynArray(const DynArray& o) : a_(0), n_(0), cap_(0) {
        for (int i = 0; i < o.n_; i++) push(o.a_[i]);
    }
    DynArray& operator=(const DynArray& o) {
        if (this != &o) {
            n_ = 0;
            for (int i = 0; i < o.n_; i++) push(o.a_[i]);
        }
        return *this;
    }
    ~DynArray() { delete[] a_; }

    void push(const T& v) {
        T copy = v;                 // safe even if v lives inside this array
        if (n_ == cap_) grow();
        a_[n_++] = copy;
    }
    void pop() { if (n_ > 0) n_--; }
    T& operator[](int i) { return a_[i]; }
    const T& operator[](int i) const { return a_[i]; }
    T& back() { return a_[n_ - 1]; }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    void clear() { n_ = 0; }
    void removeAt(int i) {
        for (int k = i; k + 1 < n_; k++) a_[k] = a_[k + 1];
        n_--;
    }
};

// Split "a|b|c" into pieces
inline void splitStr(const string& s, char sep, DynArray<string>& out) {
    out.clear();
    string cur;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == sep) { out.push(cur); cur.clear(); }
        else cur += s[i];
    }
    out.push(cur);
}

// ---------------------------------------------------------------------
// Stack : LIFO (used for undo/redo and iterative graph traversal)
// ---------------------------------------------------------------------
template <class T>
class Stack {
    DynArray<T> a_;
public:
    void push(const T& v) { a_.push(v); }
    T pop() { T v = a_.back(); a_.pop(); return v; }
    T& top() { return a_.back(); }
    bool empty() const { return a_.empty(); }
    int size() const { return a_.size(); }
    void clear() { a_.clear(); }
};

// ---------------------------------------------------------------------
// Queue : FIFO built on a singly linked list
// ---------------------------------------------------------------------
template <class T>
class Queue {
    struct Node { T v; Node* next; Node(const T& x) : v(x), next(0) {} };
    Node *head_, *tail_;
    int n_;
    Queue(const Queue&);              // not copyable
    Queue& operator=(const Queue&);
public:
    Queue() : head_(0), tail_(0), n_(0) {}
    ~Queue() { while (head_) { Node* t = head_; head_ = head_->next; delete t; } }
    void push(const T& v) {
        Node* nd = new Node(v);
        if (tail_) tail_->next = nd; else head_ = nd;
        tail_ = nd;
        n_++;
    }
    T pop() {
        Node* t = head_;
        T v = t->v;
        head_ = t->next;
        if (!head_) tail_ = 0;
        delete t;
        n_--;
        return v;
    }
    bool empty() const { return n_ == 0; }
    int size() const { return n_; }
    template <class F> void forEach(F f) const {
        for (Node* x = head_; x; x = x->next) f(x->v);
    }
};

// ---------------------------------------------------------------------
// Heap : binary heap / priority queue. Better(a,b) == true means a comes out first.
// ---------------------------------------------------------------------
template <class T, class Better>
class Heap {
    DynArray<T> a_;
    Better better_;
    void swp(int i, int j) { T t = a_[i]; a_[i] = a_[j]; a_[j] = t; }
    void up(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (better_(a_[i], a_[p])) { swp(i, p); i = p; } else break;
        }
    }
    void down(int i) {
        int n = a_.size();
        for (;;) {
            int l = 2 * i + 1, r = l + 1, b = i;
            if (l < n && better_(a_[l], a_[b])) b = l;
            if (r < n && better_(a_[r], a_[b])) b = r;
            if (b == i) break;
            swp(i, b);
            i = b;
        }
    }
public:
    void push(const T& v) { a_.push(v); up(a_.size() - 1); }
    T pop() {
        T top = a_[0];
        a_[0] = a_.back();
        a_.pop();
        if (!a_.empty()) down(0);
        return top;
    }
    const T& top() const { return a_[0]; }
    bool empty() const { return a_.empty(); }
    int size() const { return a_.size(); }
    void clear() { a_.clear(); }
};

// ---------------------------------------------------------------------
// DList : doubly linked list (used for the daily timeline)
// ---------------------------------------------------------------------
template <class T>
class DList {
public:
    struct Node { T v; Node *prev, *next; Node(const T& x) : v(x), prev(0), next(0) {} };
private:
    Node *head_, *tail_;
    int n_;
    DList(const DList&);
    DList& operator=(const DList&);
public:
    DList() : head_(0), tail_(0), n_(0) {}
    ~DList() { while (head_) { Node* t = head_; head_ = head_->next; delete t; } }
    Node* first() const { return head_; }
    int size() const { return n_; }
    void pushBack(const T& v) {
        Node* nd = new Node(v);
        nd->prev = tail_;
        if (tail_) tail_->next = nd; else head_ = nd;
        tail_ = nd;
        n_++;
    }
    // Insert before the first node that 'v' should precede (keeps list sorted)
    template <class Less> void insertSorted(const T& v, Less less) {
        Node* cur = head_;
        while (cur && !less(v, cur->v)) cur = cur->next;
        if (!cur) { pushBack(v); return; }
        Node* nd = new Node(v);
        nd->next = cur;
        nd->prev = cur->prev;
        if (cur->prev) cur->prev->next = nd; else head_ = nd;
        cur->prev = nd;
        n_++;
    }
    void removeNode(Node* nd) {
        if (nd->prev) nd->prev->next = nd->next; else head_ = nd->next;
        if (nd->next) nd->next->prev = nd->prev; else tail_ = nd->prev;
        delete nd;
        n_--;
    }
};

// ---------------------------------------------------------------------
// HashTable : separate chaining, string keys, rehashes when load > 0.75
// ---------------------------------------------------------------------
template <class V>
class HashTable {
public:
    struct Node { string key; V val; Node* next; };
private:
    Node** b_;
    int cap_, n_;
    HashTable(const HashTable&);
    HashTable& operator=(const HashTable&);
    static unsigned long hashStr(const string& s) {
        unsigned long h = 5381;
        for (size_t i = 0; i < s.size(); i++) h = h * 33 + (unsigned char)s[i];
        return h;
    }
    void rehash() {
        int nc = cap_ * 2;
        Node** nb = new Node*[nc];
        for (int i = 0; i < nc; i++) nb[i] = 0;
        for (int i = 0; i < cap_; i++) {
            Node* x = b_[i];
            while (x) {
                Node* nx = x->next;
                unsigned long h = hashStr(x->key) % nc;
                x->next = nb[h];
                nb[h] = x;
                x = nx;
            }
        }
        delete[] b_;
        b_ = nb;
        cap_ = nc;
    }
public:
    HashTable() : b_(0), cap_(64), n_(0) {
        b_ = new Node*[cap_];
        for (int i = 0; i < cap_; i++) b_[i] = 0;
    }
    ~HashTable() {
        for (int i = 0; i < cap_; i++) {
            Node* x = b_[i];
            while (x) { Node* nx = x->next; delete x; x = nx; }
        }
        delete[] b_;
    }
    V* find(const string& k) const {
        for (Node* x = b_[hashStr(k) % cap_]; x; x = x->next)
            if (x->key == k) return &x->val;
        return 0;
    }
    void put(const string& k, const V& v) {
        V* p = find(k);
        if (p) { *p = v; return; }
        if (n_ + 1 > cap_ * 3 / 4) rehash();
        unsigned long h = hashStr(k) % cap_;
        Node* nd = new Node();
        nd->key = k;
        nd->val = v;
        nd->next = b_[h];
        b_[h] = nd;
        n_++;
    }
    bool erase(const string& k) {
        unsigned long h = hashStr(k) % cap_;
        Node* prev = 0;
        for (Node* x = b_[h]; x; prev = x, x = x->next) {
            if (x->key == k) {
                if (prev) prev->next = x->next; else b_[h] = x->next;
                delete x;
                n_--;
                return true;
            }
        }
        return false;
    }
    int size() const { return n_; }
    template <class F> void forEach(F f) const {
        for (int i = 0; i < cap_; i++)
            for (Node* x = b_[i]; x; x = x->next) f(x->key, x->val);
    }
};

// ---------------------------------------------------------------------
// Trie : prefix tree (first-child / next-sibling form to save memory).
// Each word stores the list of ids that use it.
// ---------------------------------------------------------------------
class Trie {
    struct Node {
        char c;
        Node *child, *sib;
        DynArray<int>* ids;
        Node(char ch) : c(ch), child(0), sib(0), ids(0) {}
    };
    Node* root_;
    Trie(const Trie&);
    Trie& operator=(const Trie&);

    static Node* findChild(Node* p, char c) {
        for (Node* x = p->child; x; x = x->sib)
            if (x->c == c) return x;
        return 0;
    }
    void collectFrom(Node* start, DynArray<int>& out, int limit) const {
        Stack<Node*> st;
        st.push(start);
        while (!st.empty() && out.size() < limit) {
            Node* n = st.pop();
            if (n->ids)
                for (int i = 0; i < n->ids->size() && out.size() < limit; i++)
                    out.push((*n->ids)[i]);
            for (Node* c = n->child; c; c = c->sib) st.push(c);
        }
    }
public:
    Trie() : root_(new Node(0)) {}
    ~Trie() {
        Stack<Node*> st;
        st.push(root_);
        while (!st.empty()) {
            Node* n = st.pop();
            for (Node* c = n->child; c; c = c->sib) st.push(c);
            delete n->ids;
            delete n;
        }
    }
    void insert(const string& word, int id) {
        string w = lowerStr(word);
        Node* cur = root_;
        for (size_t i = 0; i < w.size(); i++) {
            Node* nx = findChild(cur, w[i]);
            if (!nx) {
                nx = new Node(w[i]);
                nx->sib = cur->child;
                cur->child = nx;
            }
            cur = nx;
        }
        if (!cur->ids) cur->ids = new DynArray<int>();
        cur->ids->push(id);
    }
    // Collect ids of every word that starts with 'prefix'
    void collect(const string& prefix, DynArray<int>& out, int limit) const {
        string w = lowerStr(prefix);
        Node* cur = root_;
        for (size_t i = 0; i < w.size(); i++) {
            cur = findChild(cur, w[i]);
            if (!cur) return;
        }
        collectFrom(cur, out, limit);
    }
};

// ---------------------------------------------------------------------
// SumTree : segment tree for range sums (point update, range query)
// ---------------------------------------------------------------------
class SumTree {
    int n_;
    long long* t_;
    SumTree(const SumTree&);
    SumTree& operator=(const SumTree&);
public:
    explicit SumTree(int n) : n_(n) {
        t_ = new long long[2 * n_];
        for (int i = 0; i < 2 * n_; i++) t_[i] = 0;
    }
    ~SumTree() { delete[] t_; }
    void update(int i, long long delta) {
        for (i += n_; i > 0; i >>= 1) t_[i] += delta;
    }
    // sum of positions l..r inclusive
    long long query(int l, int r) const {
        long long res = 0;
        l += n_;
        r += n_ + 1;
        while (l < r) {
            if (l & 1) res += t_[l++];
            if (r & 1) res += t_[--r];
            l >>= 1;
            r >>= 1;
        }
        return res;
    }
};

// ---------------------------------------------------------------------
// Merge sort and binary search
// ---------------------------------------------------------------------
template <class T, class Less>
void msortRec(DynArray<T>& a, DynArray<T>& tmp, int l, int r, Less less) {
    if (r - l < 2) return;
    int m = (l + r) / 2;
    msortRec(a, tmp, l, m, less);
    msortRec(a, tmp, m, r, less);
    int i = l, j = m, k = l;
    while (i < m && j < r) {
        if (less(a[j], a[i])) tmp[k++] = a[j++];
        else tmp[k++] = a[i++];
    }
    while (i < m) tmp[k++] = a[i++];
    while (j < r) tmp[k++] = a[j++];
    for (k = l; k < r; k++) a[k] = tmp[k];
}

// Stable merge sort, O(n log n)
template <class T, class Less>
void mergeSort(DynArray<T>& a, Less less) {
    DynArray<T> tmp;
    for (int i = 0; i < a.size(); i++) tmp.push(a[i]);
    msortRec(a, tmp, 0, a.size(), less);
}

// First index whose key >= 'key' in an array sorted by keyOf(); O(log n)
template <class T, class K, class F>
int lowerBound(const DynArray<T>& a, K key, F keyOf) {
    int lo = 0, hi = a.size();
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (keyOf(a[mid]) < key) lo = mid + 1; else hi = mid;
    }
    return lo;
}

#endif

// =====================================================================
// PART 2: TIME MODULE (tasks, dependencies, calendar, Day Optimizer, reminders, bills)
// =====================================================================

// planner.h - The "Time" module of LifePilot.
// Tasks + dependency graph (topological sort), interval-tree calendar,
// Day Optimizer (0/1 knapsack), reminders and recurring bills (queue).
#ifndef PLANNER_H
#define PLANNER_H

#include <ctime>
#include <cstdlib>

// ---------------------------------------------------------------------
// Date and time helpers. A date is stored as a day number (days since 1970-01-01).
// ---------------------------------------------------------------------
inline int daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (int)(era * 146097 + (long)doe - 719468);
}

inline void civilFromDays(int zi, int& y, int& m, int& d) {
    long z = zi + 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long yy = (long)yoe + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp < 10 ? mp + 3 : mp - 9);
    y = (int)(yy + (m <= 2));
}

inline bool parseDate(const string& s, int& day) {
    int y, m, d;
    if (sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return false;
    if (y < 1970 || y > 2100 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    int n = daysFromCivil(y, m, d);
    int y2, m2, d2;
    civilFromDays(n, y2, m2, d2);
    if (y2 != y || m2 != m || d2 != d) return false;   // e.g. 2026-02-31
    day = n;
    return true;
}

inline string fmtDate(int day) {
    int y, m, d;
    civilFromDays(day, y, m, d);
    char buf[32];
    snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    return buf;
}

inline bool parseTime(const string& s, int& minutes) {
    int h, mi;
    if (sscanf(s.c_str(), "%d:%d", &h, &mi) != 2) return false;
    if (h < 0 || h > 24 || mi < 0 || mi > 59 || (h == 24 && mi != 0)) return false;
    minutes = h * 60 + mi;
    return true;
}

inline string fmtTime(int minutes) {
    char buf[16];
    snprintf(buf, sizeof buf, "%02d:%02d", minutes / 60, minutes % 60);
    return buf;
}

inline int todayDayNumber() {
    time_t t = time(0);
    struct tm* lt = localtime(&t);
    return daysFromCivil(lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
}

// ---------------------------------------------------------------------
// Task
// ---------------------------------------------------------------------
struct Task {
    int id;
    string title;
    int deadline;        // day number
    int dur;             // minutes
    int prio;            // 1 (low) .. 5 (high)
    bool done;
    bool deleted;
    int doneDay;
    long long bill;      // > 0 when the task is a bill payment
    DynArray<int> deps;  // ids of prerequisite tasks
    Task() : id(0), deadline(0), dur(15), prio(3), done(false), deleted(false), doneDay(0), bill(0) {}
};

// Urgency + priority score used by the heap and by the Day Optimizer
inline int taskScore(const Task& t, int today) {
    int left = t.deadline - today;
    int urgency = left < 0 ? 14 : (left > 14 ? 0 : 14 - left);
    return t.prio * 10 + urgency * 5;
}

struct Ready {
    int id, score, deadline;
};
struct ReadyBetter {
    bool operator()(const Ready& a, const Ready& b) const {
        if (a.score != b.score) return a.score > b.score;
        if (a.deadline != b.deadline) return a.deadline < b.deadline;
        return a.id < b.id;
    }
};

// ---------------------------------------------------------------------
// IntervalTree : BST keyed by start time, each node stores the maximum end
// of its subtree, so overlap queries skip whole branches. Times are absolute
// minutes (day * 1440 + minute of day).
// ---------------------------------------------------------------------
class IntervalTree {
public:
    struct Node {
        int s, e, id, maxE;
        string title;
        bool active;
        Node *l, *r;
        Node(int s_, int e_, int id_, const string& t)
            : s(s_), e(e_), id(id_), maxE(e_), title(t), active(true), l(0), r(0) {}
    };
private:
    Node* root_;
    IntervalTree(const IntervalTree&);
    IntervalTree& operator=(const IntervalTree&);
public:
    IntervalTree() : root_(0) {}
    ~IntervalTree() {
        Stack<Node*> st;
        if (root_) st.push(root_);
        while (!st.empty()) {
            Node* n = st.pop();
            if (n->l) st.push(n->l);
            if (n->r) st.push(n->r);
            delete n;
        }
    }
    Node* insert(int s, int e, int id, const string& title) {
        Node* nn = new Node(s, e, id, title);
        if (!root_) { root_ = nn; return nn; }
        Node* cur = root_;
        for (;;) {
            if (nn->e > cur->maxE) cur->maxE = nn->e;
            Node*& next = (nn->s < cur->s) ? cur->l : cur->r;
            if (!next) { next = nn; break; }
            cur = next;
        }
        return nn;
    }
    // All active intervals overlapping (qs, qe), in order of start time.
    void query(int qs, int qe, DynArray<Node*>& out) const {
        Stack<Node*> st;
        Node* cur = root_;
        while (cur || !st.empty()) {
            while (cur && cur->maxE > qs) { st.push(cur); cur = cur->l; }
            if (st.empty()) break;
            cur = st.pop();
            if (cur->active && cur->s < qe && qs < cur->e) out.push(cur);
            if (cur->s >= qe) cur = 0; else cur = cur->r;
        }
    }
};

// ---------------------------------------------------------------------
// Bills, free slots, plans
// ---------------------------------------------------------------------
struct Bill {
    string name;
    long long amount;
    int dom;     // day of month 1..28
};

struct Slot { int s, e; };   // minutes inside a day

struct PlanItem {
    int start, end;          // minutes inside the day
    string label;
    bool isEvent;
    int taskId;
};

struct Plan {
    DList<PlanItem> timeline;
    DynArray<int> chosen, unplaced;
    int freeMin, capacityMin, usedMin, totalValue, readyCount;
    Plan() : freeMin(0), capacityMin(0), usedMin(0), totalValue(0), readyCount(0) {}
};

struct PlanItemLess {
    bool operator()(const PlanItem& a, const PlanItem& b) const { return a.start < b.start; }
};

// 0/1 knapsack by dynamic programming: weights w[], values v[], capacity W.
// Fills 'chosen' with the indices of the selected items. O(n * W).
inline int knapsack(const DynArray<int>& w, const DynArray<int>& v, int W, DynArray<int>& chosen) {
    int n = w.size();
    int cols = W + 1;
    DynArray<int> dp;
    for (int i = 0; i < (n + 1) * cols; i++) dp.push(0);
    for (int i = 1; i <= n; i++) {
        for (int c = 0; c <= W; c++) {
            int best = dp[(i - 1) * cols + c];
            if (w[i - 1] <= c) {
                int take = dp[(i - 1) * cols + c - w[i - 1]] + v[i - 1];
                if (take > best) best = take;
            }
            dp[i * cols + c] = best;
        }
    }
    int c = W;
    for (int i = n; i >= 1; i--) {
        if (dp[i * cols + c] != dp[(i - 1) * cols + c]) {
            chosen.push(i - 1);
            c -= w[i - 1];
        }
    }
    return dp[n * cols + W];
}

// ---------------------------------------------------------------------
// Planner : tasks, calendar, reminders, bills
// ---------------------------------------------------------------------
class Planner {
public:
    DynArray<Task> tasks;                       // task with id k is tasks[k-1]
    HashTable<int> byTitle;                     // lowercase title -> task id
    IntervalTree calendar;
    DynArray<IntervalTree::Node*> events;       // event with id k is events[k-1]
    Queue<Bill> bills;

    // ----- tasks -----
    bool validId(int id) const { return id >= 1 && id <= tasks.size() && !tasks[id - 1].deleted; }

    int addTask(const string& title, int deadline, int dur, int prio,
                const DynArray<int>& deps, long long bill) {
        Task t;
        t.id = tasks.size() + 1;
        t.title = title;
        t.deadline = deadline;
        t.dur = dur;
        t.prio = prio;
        t.bill = bill;
        t.deps = deps;
        tasks.push(t);
        byTitle.put(lowerStr(title), t.id);
        return t.id;
    }

    bool depsDone(const Task& t) const {
        for (int i = 0; i < t.deps.size(); i++) {
            int d = t.deps[i];
            if (validId(d) && !tasks[d - 1].done) return false;
        }
        return true;
    }

    // Would adding "task depends on prereq" create a cycle? DFS with an explicit stack:
    // walk the prerequisites of 'prereq'; if we reach 'task', there is a cycle.
    bool wouldCreateCycle(int task, int prereq) const {
        if (task == prereq) return true;
        DynArray<char> seen;
        for (int i = 0; i < tasks.size(); i++) seen.push(0);
        Stack<int> st;
        st.push(prereq);
        seen[prereq - 1] = 1;
        while (!st.empty()) {
            int cur = st.pop();
            if (cur == task) return true;
            const Task& t = tasks[cur - 1];
            for (int i = 0; i < t.deps.size(); i++) {
                int d = t.deps[i];
                if (validId(d) && !seen[d - 1]) { seen[d - 1] = 1; st.push(d); }
            }
        }
        return false;
    }

    bool addDependency(int task, int prereq, string& err) {
        if (!validId(task) || !validId(prereq)) { err = "Unknown task id."; return false; }
        if (wouldCreateCycle(task, prereq)) { err = "That would create a circular dependency."; return false; }
        for (int i = 0; i < tasks[task - 1].deps.size(); i++)
            if (tasks[task - 1].deps[i] == prereq) { err = "Dependency already exists."; return false; }
        tasks[task - 1].deps.push(prereq);
        return true;
    }

    // All pending tasks whose prerequisites are finished
    void readyList(int today, DynArray<Ready>& out) const {
        for (int i = 0; i < tasks.size(); i++) {
            const Task& t = tasks[i];
            if (t.deleted || t.done || !depsDone(t)) continue;
            Ready r;
            r.id = t.id;
            r.score = taskScore(t, today);
            r.deadline = t.deadline;
            out.push(r);
        }
    }

    // The k most important tasks to do next, using a heap: O(n + k log n)
    void nextTasks(int today, int k, DynArray<int>& out) const {
        Heap<Ready, ReadyBetter> h;
        DynArray<Ready> ready;
        readyList(today, ready);
        for (int i = 0; i < ready.size(); i++) h.push(ready[i]);
        while (!h.empty() && out.size() < k) out.push(h.pop().id);
    }

    // Kahn's topological sort over pending tasks. Among tasks that are free to start,
    // the heap always releases the most important first. Returns false on a cycle.
    bool topoOrder(int today, DynArray<int>& order) const {
        int n = tasks.size();
        DynArray<int> indeg;
        DynArray<DynArray<int> > rev;
        for (int i = 0; i < n; i++) { indeg.push(0); rev.push(DynArray<int>()); }
        int pending = 0;
        for (int i = 0; i < n; i++) {
            const Task& t = tasks[i];
            if (t.deleted || t.done) continue;
            pending++;
            for (int k = 0; k < t.deps.size(); k++) {
                int d = t.deps[k];
                if (validId(d) && !tasks[d - 1].done) {
                    indeg[i]++;
                    rev[d - 1].push(t.id);
                }
            }
        }
        Heap<Ready, ReadyBetter> h;
        for (int i = 0; i < n; i++) {
            const Task& t = tasks[i];
            if (t.deleted || t.done || indeg[i] != 0) continue;
            Ready r; r.id = t.id; r.score = taskScore(t, today); r.deadline = t.deadline;
            h.push(r);
        }
        while (!h.empty()) {
            int id = h.pop().id;
            order.push(id);
            for (int k = 0; k < rev[id - 1].size(); k++) {
                int nx = rev[id - 1][k];
                if (--indeg[nx - 1] == 0) {
                    const Task& t = tasks[nx - 1];
                    Ready r; r.id = nx; r.score = taskScore(t, today); r.deadline = t.deadline;
                    h.push(r);
                }
            }
        }
        return order.size() == pending;
    }

    // ----- calendar -----
    int addEvent(const string& title, int absStart, int absEnd) {
        int id = events.size() + 1;
        events.push(calendar.insert(absStart, absEnd, id, title));
        return id;
    }

    // Events overlapping a time range (sorted by start)
    void eventsBetween(int absStart, int absEnd, DynArray<IntervalTree::Node*>& out) const {
        calendar.query(absStart, absEnd, out);
    }

    // Free time inside [wakeS, wakeE] of a given day (slots of at least 15 minutes)
    void freeSlots(int day, int wakeS, int wakeE, DynArray<Slot>& out) const {
        DynArray<IntervalTree::Node*> ev;
        calendar.query(day * 1440 + wakeS, day * 1440 + wakeE, ev);
        int cursor = wakeS;
        for (int i = 0; i < ev.size(); i++) {
            int es = ev[i]->s - day * 1440;
            int ee = ev[i]->e - day * 1440;
            if (es > cursor && es - cursor >= 15) { Slot s; s.s = cursor; s.e = es; out.push(s); }
            if (ee > cursor) cursor = ee;
        }
        if (wakeE - cursor >= 15) { Slot s; s.s = cursor; s.e = wakeE; out.push(s); }
    }

    // ----- Day Optimizer -----
    // Picks the most valuable set of ready tasks that fits into the free time of a day
    // (or into limitMin minutes if that is smaller), then places them in the free slots.
    void optimizeDay(int day, int today, int wakeS, int wakeE, int limitMin, Plan& plan) const {
        DynArray<Slot> slots;
        freeSlots(day, wakeS, wakeE, slots);
        for (int i = 0; i < slots.size(); i++) plan.freeMin += slots[i].e - slots[i].s;
        plan.capacityMin = plan.freeMin;
        if (limitMin > 0 && limitMin < plan.capacityMin) plan.capacityMin = limitMin;

        // calendar events of the day go on the timeline first
        DynArray<IntervalTree::Node*> ev;
        calendar.query(day * 1440 + wakeS, day * 1440 + wakeE, ev);
        for (int i = 0; i < ev.size(); i++) {
            PlanItem it;
            it.start = ev[i]->s - day * 1440;
            it.end = ev[i]->e - day * 1440;
            it.label = ev[i]->title;
            it.isEvent = true;
            it.taskId = 0;
            plan.timeline.insertSorted(it, PlanItemLess());
        }

        // ready tasks become knapsack items: weight = 15-minute units, value = score.
        // A task longer than the biggest free gap can never be placed, so it is skipped.
        int maxSlot = 0;
        for (int i = 0; i < slots.size(); i++)
            if (slots[i].e - slots[i].s > maxSlot) maxSlot = slots[i].e - slots[i].s;
        DynArray<Ready> ready;
        readyList(today, ready);
        plan.readyCount = ready.size();
        DynArray<Ready> cand;
        for (int i = 0; i < ready.size(); i++)
            if (tasks[ready[i].id - 1].dur <= maxSlot) cand.push(ready[i]);
        int W = plan.capacityMin / 15;
        if (W <= 0) return;

        // Select with knapsack, then try to place the tasks into the gaps (first fit).
        // If the gaps are too fragmented, drop the task that did not fit and select again.
        const DynArray<Task>& tk = tasks;
        for (int round = 0; round <= ready.size() && !cand.empty(); round++) {
            DynArray<int> w, v, pick;
            for (int i = 0; i < cand.size(); i++) {
                w.push((tk[cand[i].id - 1].dur + 14) / 15);
                v.push(cand[i].score);
            }
            int best = knapsack(w, v, W, pick);
            DynArray<int> ids;
            for (int i = 0; i < pick.size(); i++) ids.push(cand[pick[i]].id);
            // place the longest tasks first (first-fit decreasing): it fits more tasks into split-up free time
            mergeSort(ids, [&tk, today](int a, int b) {
                if (tk[a - 1].dur != tk[b - 1].dur) return tk[a - 1].dur > tk[b - 1].dur;
                if (tk[a - 1].deadline != tk[b - 1].deadline) return tk[a - 1].deadline < tk[b - 1].deadline;
                return taskScore(tk[a - 1], today) > taskScore(tk[b - 1], today);
            });
            DynArray<Slot> work = slots;
            DynArray<PlanItem> placed;
            DynArray<int> failed;
            for (int i = 0; i < ids.size(); i++) {
                const Task& t = tk[ids[i] - 1];
                bool ok = false;
                for (int s = 0; s < work.size() && !ok; s++) {
                    if (work[s].e - work[s].s >= t.dur) {
                        PlanItem it;
                        it.start = work[s].s;
                        it.end = work[s].s + t.dur;
                        it.label = t.title;
                        it.isEvent = false;
                        it.taskId = t.id;
                        placed.push(it);
                        work[s].s += t.dur;
                        ok = true;
                    }
                }
                if (!ok) failed.push(t.id);
            }
            if (failed.empty()) {
                for (int i = 0; i < placed.size(); i++) {
                    plan.timeline.insertSorted(placed[i], PlanItemLess());
                    plan.usedMin += placed[i].end - placed[i].start;
                    plan.chosen.push(placed[i].taskId);
                }
                plan.totalValue = best;
                return;
            }
            // remove the tasks that did not fit and select again
            DynArray<Ready> next;
            for (int i = 0; i < cand.size(); i++) {
                bool bad = false;
                for (int k = 0; k < failed.size(); k++) if (failed[k] == cand[i].id) bad = true;
                if (!bad) next.push(cand[i]);
            }
            cand = next;
        }
    }

    // ----- reminders -----
    // Pending tasks due on or before today+horizon, most urgent first (heap)
    void upcoming(int today, int horizon, DynArray<int>& out) const {
        struct Due { int deadline, prio, id; };
        struct DueBetter {
            bool operator()(const Due& a, const Due& b) const {
                if (a.deadline != b.deadline) return a.deadline < b.deadline;
                if (a.prio != b.prio) return a.prio > b.prio;
                return a.id < b.id;
            }
        };
        Heap<Due, DueBetter> h;
        for (int i = 0; i < tasks.size(); i++) {
            const Task& t = tasks[i];
            if (t.deleted || t.done || t.deadline > today + horizon) continue;
            Due d; d.deadline = t.deadline; d.prio = t.prio; d.id = t.id;
            h.push(d);
        }
        while (!h.empty()) out.push(h.pop().id);
    }

    // ----- recurring bills -----
    // Turns every recurring bill into a "Pay ..." task for the given month.
    // Each bill is taken from the queue and put back at the end (round robin).
    int generateBills(int year, int month, DynArray<int>& created) {
        int n = bills.size();
        for (int i = 0; i < n; i++) {
            Bill b = bills.pop();
            char buf[16];
            snprintf(buf, sizeof buf, " %04d-%02d", year, month);
            string title = "Pay " + b.name + buf;
            if (!byTitle.find(lowerStr(title))) {
                DynArray<int> none;
                int id = addTask(title, daysFromCivil(year, month, b.dom), 15, 4, none, b.amount);
                created.push(id);
            }
            bills.push(b);
        }
        return created.size();
    }
};

#endif

// =====================================================================
// PART 3: MONEY MODULE (expenses, budget, analytics, group settlement)
// =====================================================================

// money.h - The "Money" module of LifePilot.
// Expense tracker (segment tree for date-range totals, hash table for categories,
// merge sort + binary search for listing) and group debt simplification (two max-heaps).
#ifndef MONEY_H
#define MONEY_H


struct Expense {
    int id;
    int day;
    string cat;
    long long amt;
    string desc;
    bool deleted;
    Expense() : id(0), day(0), amt(0), deleted(false) {}
};

struct CatTotal {
    string cat;
    long long total;
};

// ---------------------------------------------------------------------
// MoneyBook : all personal expenses and the monthly budget
// ---------------------------------------------------------------------
class MoneyBook {
public:
    static const int NDAYS = 2192;     // 6 years of dates starting 2025-01-01
    DynArray<Expense> ex;              // expense with id k is ex[k-1]
    HashTable<long long> catTotals;    // category -> total spent
    long long budget;                  // monthly budget (0 = not set)
    int baseDay;

    MoneyBook() : budget(0), tree_(NDAYS), sortedDirty_(true) {
        baseDay = daysFromCivil(2025, 1, 1);
    }

    bool inRange(int day) const { return day >= baseDay && day < baseDay + NDAYS; }

    int add(int day, const string& cat, long long amt, const string& desc) {
        Expense e;
        e.id = ex.size() + 1;
        e.day = day;
        e.cat = lowerStr(cat);
        e.amt = amt;
        e.desc = desc;
        ex.push(e);
        apply(e, +1);
        sortedDirty_ = true;
        return e.id;
    }

    void remove(int id) {
        if (id < 1 || id > ex.size() || ex[id - 1].deleted) return;
        ex[id - 1].deleted = true;
        apply(ex[id - 1], -1);
        sortedDirty_ = true;
    }

    void restore(int id) {
        if (id < 1 || id > ex.size() || !ex[id - 1].deleted) return;
        ex[id - 1].deleted = false;
        apply(ex[id - 1], +1);
        sortedDirty_ = true;
    }

    // Load an expense from a saved file
    void load(const Expense& e) {
        ex.push(e);
        if (!e.deleted) apply(e, +1);
        sortedDirty_ = true;
    }

    // Total spent between two dates (inclusive): O(log n) with the segment tree
    long long rangeTotal(int d1, int d2) const {
        if (d1 > d2) { int t = d1; d1 = d2; d2 = t; }
        if (d1 < baseDay) d1 = baseDay;
        if (d2 >= baseDay + NDAYS) d2 = baseDay + NDAYS - 1;
        if (d1 > d2) return 0;
        return tree_.query(d1 - baseDay, d2 - baseDay);
    }

    long long monthTotal(int year, int month) const {
        int first = daysFromCivil(year, month, 1);
        int ny = month == 12 ? year + 1 : year;
        int nm = month == 12 ? 1 : month + 1;
        return rangeTotal(first, daysFromCivil(ny, nm, 1) - 1);
    }

    // Categories sorted from highest to lowest spending
    void topCategories(DynArray<CatTotal>& out) const {
        catTotals.forEach([&out](const string& k, const long long& v) {
            if (v > 0) { CatTotal c; c.cat = k; c.total = v; out.push(c); }
        });
        mergeSort(out, [](const CatTotal& a, const CatTotal& b) { return a.total > b.total; });
    }

    // Expense ids sorted by date (cached). Used for binary search by date.
    const DynArray<int>& byDay() {
        if (sortedDirty_) {
            sorted_.clear();
            for (int i = 0; i < ex.size(); i++)
                if (!ex[i].deleted) sorted_.push(i + 1);
            const DynArray<Expense>& e = ex;
            mergeSort(sorted_, [&e](int a, int b) { return e[a - 1].day < e[b - 1].day; });
            sortedDirty_ = false;
        }
        return sorted_;
    }

    // All expenses on one date: binary search for the first one, then walk forward
    void onDate(int day, DynArray<int>& out) {
        const DynArray<int>& s = byDay();
        const DynArray<Expense>& e = ex;
        int i = lowerBound(s, day, [&e](int id) { return e[id - 1].day; });
        while (i < s.size() && ex[s[i] - 1].day == day) out.push(s[i++]);
    }

    // Expense ids sorted by amount (largest first)
    void byAmount(DynArray<int>& out) const {
        for (int i = 0; i < ex.size(); i++)
            if (!ex[i].deleted) out.push(i + 1);
        const DynArray<Expense>& e = ex;
        mergeSort(out, [&e](int a, int b) { return e[a - 1].amt > e[b - 1].amt; });
    }

private:
    SumTree tree_;
    DynArray<int> sorted_;
    bool sortedDirty_;

    void apply(const Expense& e, int sign) {
        tree_.update(e.day - baseDay, sign * e.amt);
        long long* p = catTotals.find(e.cat);
        if (p) *p += sign * e.amt; else catTotals.put(e.cat, sign * e.amt);
    }
};

// ---------------------------------------------------------------------
// Group : shared expenses and debt simplification
// ---------------------------------------------------------------------
struct Transfer {
    int from, to;
    long long amt;
};

struct Group {
    string name;
    DynArray<string> members;
    DynArray<long long> balance;   // > 0: is owed money, < 0: owes money
    DynArray<string> history;
    int naiveDebts;                // how many separate debts were created

    Group() : naiveDebts(0) {}

    int memberIndex(const string& n) const {
        string k = lowerStr(n);
        for (int i = 0; i < members.size(); i++)
            if (lowerStr(members[i]) == k) return i;
        return -1;
    }

    // payer paid 'amount' for the people in 'who' (equal split, remainder rupees go to the first people)
    void addPayment(int payer, long long amount, const DynArray<int>& who, const string& desc) {
        int k = who.size();
        long long share = amount / k, rem = amount % k;
        balance[payer] += amount;
        for (int i = 0; i < k; i++) {
            long long part = share + (i < rem ? 1 : 0);
            balance[who[i]] -= part;
            if (who[i] != payer) naiveDebts++;
        }
        char buf[64];
        snprintf(buf, sizeof buf, "%s paid Rs %lld for %d people", members[payer].c_str(), amount, k);
        history.push(string(buf) + (desc.empty() ? "" : " (" + desc + ")"));
    }

    // Minimum-payment settlement: repeatedly match the biggest creditor with the
    // biggest debtor using two max-heaps. Needs at most (members - 1) payments.
    void settle(DynArray<Transfer>& out) const {
        struct Entry { int who; long long amt; };
        struct Bigger {
            bool operator()(const Entry& a, const Entry& b) const { return a.amt > b.amt; }
        };
        Heap<Entry, Bigger> cred, debt;
        for (int i = 0; i < balance.size(); i++) {
            Entry e; e.who = i;
            if (balance[i] > 0) { e.amt = balance[i]; cred.push(e); }
            else if (balance[i] < 0) { e.amt = -balance[i]; debt.push(e); }
        }
        while (!cred.empty() && !debt.empty()) {
            Entry c = cred.pop(), d = debt.pop();
            long long pay = c.amt < d.amt ? c.amt : d.amt;
            Transfer t; t.from = d.who; t.to = c.who; t.amt = pay;
            out.push(t);
            c.amt -= pay;
            d.amt -= pay;
            if (c.amt > 0) cred.push(c);
            if (d.amt > 0) debt.push(d);
        }
    }
};

#endif

// =====================================================================
// PART 4: STRESS TEST (benchmark)
// =====================================================================

// benchmark.h - Stress test: compares each optimised structure with a simple approach.
#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <chrono>
#include <iostream>
#include <iomanip>

namespace bench {

static unsigned long long rngState = 88172645463325252ULL;
inline unsigned rnd() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 7;
    rngState ^= rngState << 17;
    return (unsigned)((rngState >> 11) & 0x7fffffff);
}

inline double nowMs() {
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

inline string randWord(int len) {
    string s;
    for (int i = 0; i < len; i++) s += (char)('a' + rnd() % 26);
    return s;
}

inline void row(const char* name, const char* optimised, double tOpt, const char* simple, double tSimple) {
    std::cout << std::left << std::setw(30) << name
              << std::setw(22) << optimised << std::right << std::setw(10) << std::fixed << std::setprecision(2) << tOpt << " ms   "
              << std::left << std::setw(18) << simple << std::right << std::setw(10) << tSimple << " ms   "
              << "x" << std::setprecision(1) << (tOpt > 0.0005 ? tSimple / tOpt : tSimple / 0.0005) << "\n";
}

inline void run() {
    const int N_TASKS = 10000, N_EXP = 50000, N_EV = 10000, Q = 2000;
    volatile long long sink = 0;
    std::cout << "\nGenerating " << N_TASKS << " tasks, " << N_EXP << " expenses and "
              << N_EV << " calendar events ...\n\n";
    std::cout << std::left << std::setw(30) << "Operation" << std::setw(22) << "Our structure"
              << std::right << std::setw(13) << "time" << "   " << std::left << std::setw(18) << "Simple approach"
              << std::right << std::setw(13) << "time" << "   speed-up\n";
    std::cout << std::string(112, '-') << "\n";

    int today = daysFromCivil(2026, 6, 1);

    // ---- 1. Heap: top 10 tasks ----
    Planner* pl = new Planner();
    for (int i = 0; i < N_TASKS; i++) {
        DynArray<int> deps;
        if (i > 10 && rnd() % 5 == 0) deps.push(1 + rnd() % i);
        pl->addTask(randWord(7), today + (int)(rnd() % 60), 15 + 15 * (int)(rnd() % 8), 1 + (int)(rnd() % 5), deps, 0);
    }
    double t0 = nowMs();
    for (int q = 0; q < 50; q++) { DynArray<int> out; pl->nextTasks(today, 10, out); sink += out.size(); }
    double tHeap = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < 50; q++) {
        DynArray<Ready> r;
        pl->readyList(today, r);
        mergeSort(r, ReadyBetter());
        sink += r.size() > 10 ? 10 : r.size();
    }
    double tSort = nowMs() - t0;
    row("Next 10 tasks (x50)", "Heap", tHeap, "Sort everything", tSort);

    // ---- 2. Topological sort ----
    t0 = nowMs();
    DynArray<int> order;
    bool ok = pl->topoOrder(today, order);
    double tTopo = nowMs() - t0;
    std::cout << std::left << std::setw(30) << "Dependency plan (all tasks)" << std::setw(22) << "Topological sort"
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << tTopo << " ms   ordered "
              << order.size() << " tasks, no cycle: " << (ok ? "yes" : "NO") << "\n";

    // ---- 3. Hash table vs linear search ----
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int id = 1 + (int)(rnd() % N_TASKS);
        int* p = pl->byTitle.find(lowerStr(pl->tasks[id - 1].title));
        sink += p ? *p : 0;
    }
    double tHash = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int id = 1 + (int)(rnd() % N_TASKS);
        string key = lowerStr(pl->tasks[id - 1].title);
        for (int i = 0; i < pl->tasks.size(); i++)
            if (lowerStr(pl->tasks[i].title) == key) { sink += i; break; }
    }
    double tLin = nowMs() - t0;
    row("Find task by title (x2000)", "Hash table", tHash, "Linear search", tLin);

    // ---- 4. Trie vs linear scan ----
    Trie* trie = new Trie();
    for (int i = 0; i < pl->tasks.size(); i++) trie->insert(pl->tasks[i].title, i + 1);
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        DynArray<int> out;
        trie->collect(randWord(3), out, 1000000);
        sink += out.size();
    }
    double tTrie = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        string pre = randWord(3);
        int cnt = 0;
        for (int i = 0; i < pl->tasks.size(); i++)
            if (pl->tasks[i].title.compare(0, 3, pre) == 0) cnt++;
        sink += cnt;
    }
    double tScan = nowMs() - t0;
    row("Prefix search (x2000)", "Trie", tTrie, "Scan all titles", tScan);
    delete trie;

    // ---- 5. Interval tree vs linear scan ----
    Planner* cal = new Planner();
    for (int i = 0; i < N_EV; i++) {
        int s = (today + (int)(rnd() % 365)) * 1440 + (int)(rnd() % 1300);
        cal->addEvent("e", s, s + 30 + (int)(rnd() % 90));
    }
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int s = (today + (int)(rnd() % 365)) * 1440 + (int)(rnd() % 1300);
        DynArray<IntervalTree::Node*> out;
        cal->eventsBetween(s, s + 60, out);
        sink += out.size();
    }
    double tIv = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int s = (today + (int)(rnd() % 365)) * 1440 + (int)(rnd() % 1300);
        int cnt = 0;
        for (int i = 0; i < cal->events.size(); i++)
            if (cal->events[i]->s < s + 60 && s < cal->events[i]->e) cnt++;
        sink += cnt;
    }
    double tIvLin = nowMs() - t0;
    row("Calendar clash check (x2000)", "Interval tree", tIv, "Check every event", tIvLin);
    delete cal;
    delete pl;

    // ---- 6. Segment tree vs linear scan ----
    MoneyBook* mb = new MoneyBook();
    int base = daysFromCivil(2026, 1, 1);
    for (int i = 0; i < N_EXP; i++)
        mb->add(base + (int)(rnd() % 365), "food", 50 + (int)(rnd() % 2000), "x");
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int a = base + (int)(rnd() % 300);
        sink += mb->rangeTotal(a, a + (int)(rnd() % 60));
    }
    double tSeg = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int a = base + (int)(rnd() % 300), b = a + (int)(rnd() % 60);
        long long sum = 0;
        for (int i = 0; i < mb->ex.size(); i++)
            if (mb->ex[i].day >= a && mb->ex[i].day <= b) sum += mb->ex[i].amt;
        sink += sum;
    }
    double tSegLin = nowMs() - t0;
    row("Spend between dates (x2000)", "Segment tree", tSeg, "Add up all records", tSegLin);

    // ---- 7. Binary search by date ----
    mb->byDay();   // build the sorted index once
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        DynArray<int> out;
        mb->onDate(base + (int)(rnd() % 365), out);
        sink += out.size();
    }
    double tBin = nowMs() - t0;
    t0 = nowMs();
    for (int q = 0; q < Q; q++) {
        int d = base + (int)(rnd() % 365), cnt = 0;
        for (int i = 0; i < mb->ex.size(); i++)
            if (mb->ex[i].day == d) cnt++;
        sink += cnt;
    }
    double tBinLin = nowMs() - t0;
    row("Expenses on one date (x2000)", "Binary search", tBin, "Scan all records", tBinLin);
    delete mb;

    // ---- 8. Knapsack ----
    DynArray<int> w, v, chosen;
    for (int i = 0; i < 300; i++) { w.push(1 + (int)(rnd() % 8)); v.push(10 + (int)(rnd() % 90)); }
    t0 = nowMs();
    int best = knapsack(w, v, 96, chosen);
    double tK = nowMs() - t0;
    std::cout << std::left << std::setw(30) << "Day Optimizer" << std::setw(22) << "Knapsack DP"
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << tK
              << " ms   300 ready tasks, 24 free hours: picked " << chosen.size() << " tasks, value " << best << "\n";

    // ---- 9. Debt simplification ----
    Group g;
    const int M = 100;
    for (int i = 0; i < M; i++) { g.members.push("m" + std::to_string(i)); g.balance.push(0); }
    for (int p = 0; p < 2000; p++) {
        DynArray<int> who;
        int k = 2 + (int)(rnd() % 4);
        for (int j = 0; j < k; j++) who.push((int)(rnd() % M));
        g.addPayment((int)(rnd() % M), 100 + (int)(rnd() % 5000), who, "");
    }
    t0 = nowMs();
    DynArray<Transfer> tr;
    g.settle(tr);
    double tD = nowMs() - t0;
    DynArray<long long> chk = g.balance;
    for (int i = 0; i < tr.size(); i++) { chk[tr[i].from] += tr[i].amt; chk[tr[i].to] -= tr[i].amt; }
    bool zero = true;
    for (int i = 0; i < M; i++) if (chk[i] != 0) zero = false;
    std::cout << std::left << std::setw(30) << "Group debt settlement" << std::setw(22) << "Two max-heaps"
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << tD
              << " ms   2000 payments, " << M << " people: " << g.naiveDebts << " separate debts -> "
              << tr.size() << " payments (limit " << (M - 1) << "), everyone settled: " << (zero ? "yes" : "NO") << "\n";

    std::cout << std::string(112, '-') << "\n";
    (void)sink;
}

}  // namespace bench

#endif

// =====================================================================
// PART 5: APPLICATION (menus, undo/redo, search, saving, reports)
// =====================================================================

// LifePilot - A Smart Daily Life Manager (DSA Lab Final Project)
// Console application in standard C++11. See README.md.

#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>

using std::cout;
using std::cin;
using std::endl;
using std::ifstream;
using std::ofstream;

struct EndOfInput {};

// ---------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------
static string ask(const string& prompt) {
    cout << prompt;
    cout.flush();
    string s;
    if (!std::getline(cin, s)) throw EndOfInput();
    return trim(s);
}

static bool parseLL(const string& s, long long& v) {
    if (s.empty()) return false;
    char* end = 0;
    long long x = strtoll(s.c_str(), &end, 10);
    if (*end != 0) return false;
    v = x;
    return true;
}

static int readInt(const string& prompt, int lo, int hi) {
    for (;;) {
        long long v;
        if (parseLL(ask(prompt), v) && v >= lo && v <= hi) return (int)v;
        cout << "  Please enter a number from " << lo << " to " << hi << ".\n";
    }
}

static long long readMoney(const string& prompt) {
    for (;;) {
        long long v;
        if (parseLL(ask(prompt), v) && v >= 0 && v < 1000000000LL) return v;
        cout << "  Please enter a whole amount in rupees (0 or more).\n";
    }
}

static string readText(const string& prompt) {
    for (;;) {
        string s = ask(prompt);
        if (!s.empty()) return s;
        cout << "  This cannot be empty.\n";
    }
}

// Accepts: YYYY-MM-DD, today, tomorrow, +N, -N. Empty = defaultDay.
static int readDay(const string& prompt, int todayNo, int defaultDay) {
    for (;;) {
        string s = ask(prompt);
        if (s.empty()) return defaultDay;
        string l = lowerStr(s);
        if (l == "today") return todayNo;
        if (l == "tomorrow") return todayNo + 1;
        long long off;
        if ((s[0] == '+' || s[0] == '-') && parseLL(s.substr(s[0] == '+' ? 1 : 0), off) && off > -3000 && off < 3000)
            return todayNo + (int)off;
        int d;
        if (parseDate(s, d)) return d;
        cout << "  Use YYYY-MM-DD, today, tomorrow, or +N / -N days.\n";
    }
}

static int readTimeOfDay(const string& prompt) {
    for (;;) {
        int m;
        if (parseTime(ask(prompt), m)) return m;
        cout << "  Use 24-hour time like 09:30.\n";
    }
}

static string pad(const string& s, size_t w) { string r = s; while (r.size() < w) r += ' '; return r; }
static string padl(const string& s, size_t w) { string r = s; while (r.size() < w) r = " " + r; return r; }

static string rs(long long v) { return "Rs " + std::to_string(v); }

static string clean(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++)
        if (r[i] == '|' || r[i] == '\n' || r[i] == '\r') r[i] = ' ';
    return r;
}

static string durText(int minutes) {
    if (minutes % 60 == 0) return std::to_string(minutes / 60) + "h";
    if (minutes < 60) return std::to_string(minutes) + "m";
    return std::to_string(minutes / 60) + "h " + std::to_string(minutes % 60) + "m";
}

static void header(const string& t) { cout << "\n=== " << t << " ===\n"; }

// ---------------------------------------------------------------------
// Undo / redo actions
// ---------------------------------------------------------------------
enum { A_TASK = 1, A_COMPLETE, A_EVENT, A_EXPENSE };
struct Action {
    int type, id, id2;
    Action() : type(0), id(0), id2(0) {}
};

static const int KEY_EXPENSE = 10000000;
static const int KEY_EVENT = 20000000;

// ---------------------------------------------------------------------
// The application
// ---------------------------------------------------------------------
class App {
public:
    Planner pl;
    MoneyBook mb;
    DynArray<Group> groups;
    Trie index;                    // search index for tasks, expenses and events
    Stack<Action> undoSt, redoSt;
    int today, wakeS, wakeE;
    string user;

    App() : today(todayDayNumber()), wakeS(8 * 60), wakeE(22 * 60) {}

    // ----- indexing -----
    void indexText(const string& text, int key) {
        index.insert(text, key);
        string w;
        int words = 0;
        for (size_t i = 0; i <= text.size(); i++) {
            if (i == text.size() || text[i] == ' ') {
                if (!w.empty()) { index.insert(w, key); words++; w.clear(); }
            } else w += text[i];
        }
        (void)words;
    }

    // ----- creating things (shared by the menus, undo, load and demo) -----
    int createTask(const string& title, int deadline, int dur, int prio, const DynArray<int>& deps, long long bill) {
        int id = pl.addTask(title, deadline, dur, prio, deps, bill);
        indexText(title, id);
        return id;
    }
    int createEvent(const string& title, int absS, int absE) {
        int id = pl.addEvent(title, absS, absE);
        indexText(title, KEY_EVENT + id);
        return id;
    }
    int createExpense(int day, const string& cat, long long amt, const string& desc) {
        int id = mb.add(day, cat, amt, desc);
        indexText(desc, KEY_EXPENSE + id);
        indexText(cat, KEY_EXPENSE + id);
        return id;
    }
    void record(int type, int id, int id2 = 0) {
        Action a; a.type = type; a.id = id; a.id2 = id2;
        undoSt.push(a);
        redoSt.clear();
    }

    // ----- printing -----
    string dueText(int deadline) const {
        int left = deadline - today;
        if (left < 0) return "overdue by " + std::to_string(-left) + "d";
        if (left == 0) return "due today";
        if (left == 1) return "due tomorrow";
        return "due in " + std::to_string(left) + "d";
    }

    string statusText(const Task& t) const {
        if (t.done) return "DONE";
        string blocked;
        for (int i = 0; i < t.deps.size(); i++) {
            int d = t.deps[i];
            if (pl.validId(d) && !pl.tasks[d - 1].done) blocked += (blocked.empty() ? "#" : ", #") + std::to_string(d);
        }
        return blocked.empty() ? "READY" : "BLOCKED by " + blocked;
    }

    void printTask(int id) const {
        const Task& t = pl.tasks[id - 1];
        cout << "  #" << pad(std::to_string(t.id), 3) << " [P" << t.prio << "] " << pad(t.title, 30)
             << " " << fmtDate(t.deadline) << " (" << pad(dueText(t.deadline), 14) << ") "
             << pad(durText(t.dur), 6) << " " << statusText(t) << "\n";
    }

    void printExpense(int id) const {
        const Expense& e = mb.ex[id - 1];
        cout << "  #" << pad(std::to_string(e.id), 4) << "  " << fmtDate(e.day) << "  " << pad(e.cat, 12)
             << pad(rs(e.amt), 10) << " " << e.desc << "\n";
    }

    // =================================================================
    // 1. Tasks
    // =================================================================
    void taskMenu() {
        for (;;) {
            header("TASKS & PLANNER");
            cout << " 1. Add a task\n 2. List pending tasks\n 3. What should I do next?\n"
                    " 4. Mark a task as done\n 5. Add a prerequisite to a task\n"
                    " 6. Dependency plan (order to do everything)\n 0. Back\n";
            int c = readInt("Choose: ", 0, 6);
            if (c == 0) return;
            if (c == 1) addTaskUI();
            else if (c == 2) listPending();
            else if (c == 3) nextUI();
            else if (c == 4) completeUI();
            else if (c == 5) dependencyUI();
            else if (c == 6) planUI();
        }
    }

    void addTaskUI() {
        string title = readText("Title: ");
        int deadline = readDay("Deadline (YYYY-MM-DD, today, +N): ", today, today);
        int dur = readInt("Duration in minutes (15-600): ", 15, 600);
        int prio = readInt("Priority 1 (low) - 5 (high): ", 1, 5);
        DynArray<int> deps;
        string ds = ask("Prerequisite task ids, comma separated (blank = none): ");
        if (!ds.empty()) {
            DynArray<string> parts;
            splitStr(ds, ',', parts);
            for (int i = 0; i < parts.size(); i++) {
                long long v;
                if (parseLL(trim(parts[i]), v) && pl.validId((int)v)) deps.push((int)v);
                else cout << "  Ignored unknown prerequisite '" << trim(parts[i]) << "'.\n";
            }
        }
        long long bill = readMoney("Bill amount in rupees (0 if this is not a bill): ");
        int id = createTask(title, deadline, dur, prio, deps, bill);
        record(A_TASK, id);
        cout << "Task #" << id << " added.\n";
    }

    void listPending() {
        DynArray<int> ids;
        for (int i = 0; i < pl.tasks.size(); i++)
            if (!pl.tasks[i].deleted && !pl.tasks[i].done) ids.push(i + 1);
        if (ids.empty()) { cout << "No pending tasks.\n"; return; }
        const DynArray<Task>& tk = pl.tasks;
        mergeSort(ids, [&tk](int a, int b) { return tk[a - 1].deadline < tk[b - 1].deadline; });
        header("Pending tasks (by deadline)");
        for (int i = 0; i < ids.size(); i++) printTask(ids[i]);
    }

    void nextUI() {
        DynArray<int> out;
        pl.nextTasks(today, 5, out);
        if (out.empty()) { cout << "Nothing ready to do - all done or blocked!\n"; return; }
        header("Do these next (urgency + priority, prerequisites finished)");
        for (int i = 0; i < out.size(); i++) {
            cout << " " << (i + 1) << ".";
            printTask(out[i]);
        }
    }

    void completeUI() {
        int id = readInt("Task id to mark done: ", 1, pl.tasks.size() > 0 ? pl.tasks.size() : 1);
        if (!pl.validId(id)) { cout << "No such task.\n"; return; }
        Task& t = pl.tasks[id - 1];
        if (t.done) { cout << "Already done.\n"; return; }
        if (!pl.depsDone(t)) { cout << "Blocked: " << statusText(t) << ". Finish the prerequisites first.\n"; return; }
        t.done = true;
        t.doneDay = today;
        int expId = 0;
        if (t.bill > 0 && mb.inRange(today)) {
            expId = createExpense(today, "bills", t.bill, t.title);
            cout << "Bill paid: " << rs(t.bill) << " recorded as an expense.\n";
            budgetCheck(today);
        }
        record(A_COMPLETE, id, expId);
        cout << "Task #" << id << " marked done.\n";
    }

    void dependencyUI() {
        if (pl.tasks.size() < 2) { cout << "Add at least two tasks first.\n"; return; }
        int task = readInt("Task id: ", 1, pl.tasks.size());
        int pre = readInt("It cannot start before task id: ", 1, pl.tasks.size());
        string err;
        if (pl.addDependency(task, pre, err)) cout << "Task #" << task << " now waits for task #" << pre << ".\n";
        else cout << "Not added: " << err << "\n";
    }

    void planUI() {
        DynArray<int> order;
        bool ok = pl.topoOrder(today, order);
        header("Dependency plan");
        if (!ok) cout << "Warning: a circular dependency exists, so only part of the plan can be shown.\n";
        if (order.empty()) { cout << "No pending tasks.\n"; return; }
        for (int i = 0; i < order.size(); i++) {
            cout << " " << padl(std::to_string(i + 1), 2) << ".";
            printTask(order[i]);
        }
    }

    // =================================================================
    // 2. Calendar
    // =================================================================
    void calendarMenu() {
        for (;;) {
            header("CALENDAR");
            cout << " 1. Add an event (class, meeting...)\n 2. Show a day's events\n"
                    " 3. Show free time on a day\n 0. Back\n";
            int c = readInt("Choose: ", 0, 3);
            if (c == 0) return;
            if (c == 1) addEventUI();
            else if (c == 2) showDay();
            else if (c == 3) freeUI();
        }
    }

    void addEventUI() {
        string title = readText("Event title: ");
        int day = readDay("Date (YYYY-MM-DD, today, +N): ", today, today);
        int s = readTimeOfDay("Start time (HH:MM): ");
        int e = readTimeOfDay("End time (HH:MM): ");
        if (e <= s) { cout << "End time must be after start time.\n"; return; }
        DynArray<IntervalTree::Node*> clash;
        pl.eventsBetween(day * 1440 + s, day * 1440 + e, clash);
        if (!clash.empty()) {
            cout << "Clash! That time overlaps with:\n";
            for (int i = 0; i < clash.size(); i++)
                cout << "  " << fmtTime(clash[i]->s - day * 1440) << "-" << fmtTime(clash[i]->e - day * 1440)
                     << "  " << clash[i]->title << "\n";
            cout << "Event not added.\n";
            return;
        }
        int id = createEvent(title, day * 1440 + s, day * 1440 + e);
        record(A_EVENT, id);
        cout << "Event #" << id << " added.\n";
    }

    void showDay() {
        int day = readDay("Date (default today): ", today, today);
        DynArray<IntervalTree::Node*> ev;
        pl.eventsBetween(day * 1440, day * 1440 + 1440, ev);
        header("Events on " + fmtDate(day));
        if (ev.empty()) cout << "  (none)\n";
        for (int i = 0; i < ev.size(); i++)
            cout << "  " << fmtTime(ev[i]->s - day * 1440) << "-" << fmtTime(ev[i]->e - day * 1440) << "  " << ev[i]->title << "\n";
    }

    void freeUI() {
        int day = readDay("Date (default today): ", today, today);
        DynArray<Slot> sl;
        pl.freeSlots(day, wakeS, wakeE, sl);
        header("Free time on " + fmtDate(day) + " (" + fmtTime(wakeS) + "-" + fmtTime(wakeE) + ")");
        int total = 0;
        if (sl.empty()) cout << "  (no free time)\n";
        for (int i = 0; i < sl.size(); i++) {
            cout << "  " << fmtTime(sl[i].s) << "-" << fmtTime(sl[i].e) << "  (" << durText(sl[i].e - sl[i].s) << ")\n";
            total += sl[i].e - sl[i].s;
        }
        cout << "  Total free: " << durText(total) << "\n";
    }

    // =================================================================
    // 3. Day Optimizer
    // =================================================================
    void optimizerUI() {
        header("DAY OPTIMIZER");
        int day = readDay("Plan which day? (default today): ", today, today);
        int hours = readInt("Limit work time to how many hours? (0 = use all free time): ", 0, 16);
        Plan plan;
        pl.optimizeDay(day, today, wakeS, wakeE, hours * 60, plan);
        cout << "\nDay plan for " << fmtDate(day) << "\n";
        cout << "Free time: " << durText(plan.freeMin) << "   Work budget: " << durText(plan.capacityMin)
             << "   Ready tasks: " << plan.readyCount << "\n\n";
        if (plan.timeline.first() == 0) cout << "  (nothing to schedule)\n";
        for (DList<PlanItem>::Node* n = plan.timeline.first(); n; n = n->next) {
            const PlanItem& it = n->v;
            cout << "  " << fmtTime(it.start) << "-" << fmtTime(it.end) << "  ";
            if (it.isEvent) cout << "[EVENT] " << it.label << "\n";
            else cout << "[TASK #" << it.taskId << "] " << it.label << "  (P" << pl.tasks[it.taskId - 1].prio
                      << ", " << dueText(pl.tasks[it.taskId - 1].deadline) << ")\n";
        }
        cout << "\nChosen " << plan.chosen.size() << " task(s), " << durText(plan.usedMin)
             << " of work, total value " << plan.totalValue << " (the most value that fits your free time).\n";
        if (!plan.unplaced.empty()) {
            cout << "Selected but could not be placed because free time is split into small gaps:";
            for (int i = 0; i < plan.unplaced.size(); i++) cout << " #" << plan.unplaced[i];
            cout << "\n";
        }
        int blocked = 0;
        for (int i = 0; i < pl.tasks.size(); i++) {
            const Task& t = pl.tasks[i];
            if (!t.deleted && !t.done && !pl.depsDone(t)) blocked++;
        }
        if (blocked) cout << blocked << " task(s) are waiting for prerequisites and were not considered.\n";
    }

    // =================================================================
    // 4. Expenses
    // =================================================================
    void budgetCheck(int day) {
        if (mb.budget <= 0) return;
        int y, m, d;
        civilFromDays(day, y, m, d);
        long long spent = mb.monthTotal(y, m);
        int pct = (int)(spent * 100 / mb.budget);
        if (spent > mb.budget) cout << "!! BUDGET EXCEEDED: " << rs(spent) << " spent of " << rs(mb.budget) << " this month (" << pct << "%).\n";
        else if (pct >= 80) cout << "! Warning: " << pct << "% of this month's budget used (" << rs(spent) << " of " << rs(mb.budget) << ").\n";
    }

    void expenseMenu() {
        for (;;) {
            header("EXPENSES & BUDGET");
            cout << " 1. Add an expense\n 2. Show expenses on a date\n 3. Total spent between two dates\n"
                    " 4. Monthly summary and budget\n 5. Top spending categories\n"
                    " 6. All expenses (sorted by date or amount)\n 7. Set monthly budget\n 0. Back\n";
            int c = readInt("Choose: ", 0, 7);
            if (c == 0) return;
            if (c == 1) addExpenseUI();
            else if (c == 2) {
                int day = readDay("Date (default today): ", today, today);
                DynArray<int> ids;
                mb.onDate(day, ids);
                header("Expenses on " + fmtDate(day));
                if (ids.empty()) cout << "  (none)\n";
                long long sum = 0;
                for (int i = 0; i < ids.size(); i++) { printExpense(ids[i]); sum += mb.ex[ids[i] - 1].amt; }
                if (!ids.empty()) cout << "  Total: " << rs(sum) << "\n";
            } else if (c == 3) {
                int a = readDay("From (YYYY-MM-DD, today, -N): ", today, today - 6);
                int b = readDay("To   (YYYY-MM-DD, today, -N): ", today, today);
                cout << "Spent from " << fmtDate(a < b ? a : b) << " to " << fmtDate(a < b ? b : a) << ": " << rs(mb.rangeTotal(a, b)) << "\n";
            } else if (c == 4) monthSummary();
            else if (c == 5) {
                DynArray<CatTotal> cats;
                mb.topCategories(cats);
                header("Spending by category");
                if (cats.empty()) cout << "  (no expenses yet)\n";
                for (int i = 0; i < cats.size(); i++) cout << "  " << pad(cats[i].cat, 14) << rs(cats[i].total) << "\n";
            } else if (c == 6) {
                int mode = readInt("Sort by 1) date  2) amount: ", 1, 2);
                DynArray<int> ids;
                if (mode == 1) ids = mb.byDay(); else mb.byAmount(ids);
                header(mode == 1 ? "All expenses by date" : "All expenses by amount (largest first)");
                int shown = ids.size() > 40 ? 40 : ids.size();
                for (int i = 0; i < shown; i++) printExpense(ids[i]);
                if (ids.size() > shown) cout << "  ... and " << (ids.size() - shown) << " more.\n";
                if (ids.empty()) cout << "  (none)\n";
            } else if (c == 7) {
                mb.budget = readMoney("Monthly budget in rupees (0 = no budget): ");
                cout << "Budget set to " << rs(mb.budget) << ".\n";
            }
        }
    }

    void addExpenseUI() {
        int day = readDay("Date (default today): ", today, today);
        if (!mb.inRange(day)) { cout << "Dates must be between 2025-01-01 and 2030-12-31.\n"; return; }
        string cat = readText("Category (food, transport, books, bills...): ");
        long long amt = readMoney("Amount in rupees: ");
        if (amt == 0) { cout << "Amount must be more than zero.\n"; return; }
        string desc = readText("Description: ");
        int id = createExpense(day, cat, amt, desc);
        record(A_EXPENSE, id);
        cout << "Expense #" << id << " added.\n";
        budgetCheck(day);
    }

    void monthSummary() {
        int y, m, d;
        civilFromDays(today, y, m, d);
        long long spent = mb.monthTotal(y, m);
        header("This month");
        cout << "  Spent: " << rs(spent) << "\n";
        if (mb.budget > 0) {
            cout << "  Budget: " << rs(mb.budget) << "   Used: " << (spent * 100 / mb.budget) << "%\n";
            if (spent <= mb.budget) cout << "  Remaining: " << rs(mb.budget - spent) << "\n";
            else cout << "  Over budget by " << rs(spent - mb.budget) << "\n";
            budgetCheck(today);
        } else cout << "  No budget set (use option 7).\n";
    }

    // =================================================================
    // 5. Group splitter
    // =================================================================
    int pickGroup() {
        if (groups.empty()) { cout << "No groups yet. Create one first.\n"; return -1; }
        for (int i = 0; i < groups.size(); i++) cout << "  " << (i + 1) << ". " << groups[i].name << " (" << groups[i].members.size() << " members)\n";
        return readInt("Choose group: ", 1, groups.size()) - 1;
    }

    void groupMenu() {
        for (;;) {
            header("GROUP EXPENSE SPLITTER");
            cout << " 1. Create a group\n 2. Add a shared payment\n 3. Who pays whom? (settle up)\n"
                    " 4. Show payment history\n 0. Back\n";
            int c = readInt("Choose: ", 0, 4);
            if (c == 0) return;
            if (c == 1) createGroupUI();
            else if (c == 2) paymentUI();
            else if (c == 3) settleUI();
            else if (c == 4) {
                int g = pickGroup();
                if (g < 0) continue;
                header("History: " + groups[g].name);
                if (groups[g].history.empty()) cout << "  (no payments yet)\n";
                for (int i = 0; i < groups[g].history.size(); i++) cout << "  " << (i + 1) << ". " << groups[g].history[i] << "\n";
            }
        }
    }

    void createGroupUI() {
        Group g;
        g.name = readText("Group name (e.g. Hostel Trip): ");
        DynArray<string> parts;
        splitStr(readText("Member names, comma separated: "), ',', parts);
        for (int i = 0; i < parts.size(); i++) {
            string n = trim(parts[i]);
            if (n.empty() || g.memberIndex(n) >= 0) continue;
            g.members.push(clean(n));
            g.balance.push(0);
        }
        if (g.members.size() < 2) { cout << "A group needs at least 2 different members.\n"; return; }
        groups.push(g);
        cout << "Group '" << g.name << "' created with " << g.members.size() << " members.\n";
    }

    void paymentUI() {
        int gi = pickGroup();
        if (gi < 0) return;
        Group& g = groups[gi];
        cout << "Members:";
        for (int i = 0; i < g.members.size(); i++) cout << " " << g.members[i] << (i + 1 < g.members.size() ? "," : "");
        cout << "\n";
        int payer = -1;
        while (payer < 0) {
            payer = g.memberIndex(readText("Who paid? "));
            if (payer < 0) cout << "  Not a member of this group.\n";
        }
        long long amt = 0;
        while (amt <= 0) {
            amt = readMoney("Amount paid in rupees: ");
            if (amt <= 0) cout << "  Amount must be more than zero.\n";
        }
        string desc = ask("What was it for? (optional): ");
        DynArray<int> who;
        string w = ask("Shared by (blank = everyone, or names separated by commas): ");
        if (w.empty()) {
            for (int i = 0; i < g.members.size(); i++) who.push(i);
        } else {
            DynArray<string> parts;
            splitStr(w, ',', parts);
            for (int i = 0; i < parts.size(); i++) {
                int idx = g.memberIndex(trim(parts[i]));
                if (idx < 0) cout << "  Ignored unknown member '" << trim(parts[i]) << "'.\n";
                else {
                    bool dup = false;
                    for (int k = 0; k < who.size(); k++) if (who[k] == idx) dup = true;
                    if (!dup) who.push(idx);
                }
            }
        }
        if (who.empty()) { cout << "No valid people to share with. Payment not added.\n"; return; }
        g.addPayment(payer, amt, who, clean(desc));
        cout << "Payment recorded: " << g.history.back() << ".\n";
    }

    void settleUI() {
        int gi = pickGroup();
        if (gi < 0) return;
        const Group& g = groups[gi];
        header("Balances: " + g.name);
        for (int i = 0; i < g.members.size(); i++) {
            long long b = g.balance[i];
            cout << "  " << pad(g.members[i], 14);
            if (b > 0) cout << "is owed " << rs(b) << "\n";
            else if (b < 0) cout << "owes    " << rs(-b) << "\n";
            else cout << "settled\n";
        }
        DynArray<Transfer> tr;
        g.settle(tr);
        cout << "\nTo settle everything:\n";
        if (tr.empty()) cout << "  Nothing to pay - everyone is even.\n";
        for (int i = 0; i < tr.size(); i++)
            cout << "  " << g.members[tr[i].from] << " pays " << g.members[tr[i].to] << " " << rs(tr[i].amt) << "\n";
        cout << "\nWithout simplification: " << g.naiveDebts << " separate debts. With LifePilot: " << tr.size()
             << " payment(s) (never more than " << (g.members.size() - 1) << ").\n";
    }

    // =================================================================
    // 6. Reminders & bills
    // =================================================================
    void reminderMenu() {
        for (;;) {
            header("REMINDERS & BILLS");
            cout << " 1. Upcoming deadlines\n 2. Add a recurring monthly bill\n 3. List recurring bills\n"
                    " 4. Create this month's bill tasks\n 0. Back\n";
            int c = readInt("Choose: ", 0, 4);
            if (c == 0) return;
            if (c == 1) {
                int days = readInt("Look ahead how many days? (1-60): ", 1, 60);
                DynArray<int> ids;
                pl.upcoming(today, days, ids);
                header("Due within " + std::to_string(days) + " days (most urgent first)");
                if (ids.empty()) cout << "  Nothing due. Enjoy!\n";
                for (int i = 0; i < ids.size(); i++) printTask(ids[i]);
            } else if (c == 2) {
                Bill b;
                b.name = clean(readText("Bill name (e.g. Internet): "));
                b.amount = readMoney("Amount in rupees: ");
                b.dom = readInt("Due day of the month (1-28): ", 1, 28);
                pl.bills.push(b);
                cout << "Recurring bill saved.\n";
            } else if (c == 3) {
                header("Recurring bills");
                if (pl.bills.empty()) cout << "  (none)\n";
                pl.bills.forEach([](const Bill& b) {
                    cout << "  " << pad(b.name, 20) << rs(b.amount) << "  every month on day " << b.dom << "\n";
                });
            } else if (c == 4) {
                int y, m, d;
                civilFromDays(today, y, m, d);
                DynArray<int> created;
                pl.generateBills(y, m, created);
                if (created.empty()) cout << "No new bill tasks (already created, or no bills saved).\n";
                for (int i = 0; i < created.size(); i++) {
                    const Task& t = pl.tasks[created[i] - 1];
                    indexText(t.title, t.id);
                    record(A_TASK, t.id);
                    printTask(t.id);
                }
            }
        }
    }

    // =================================================================
    // 7. Search
    // =================================================================
    void searchUI() {
        header("SEARCH");
        string p = readText("Type the start of a word (task, expense or event): ");
        DynArray<int> keys;
        index.collect(p, keys, 500);
        DynArray<int> shown;
        int count = 0;
        for (int i = 0; i < keys.size() && count < 25; i++) {
            int k = keys[i];
            bool dup = false;
            for (int j = 0; j < shown.size(); j++) if (shown[j] == k) { dup = true; break; }
            if (dup) continue;
            shown.push(k);
            if (k >= KEY_EVENT) {
                IntervalTree::Node* n = pl.events[k - KEY_EVENT - 1];
                if (!n->active) continue;
                int day = n->s / 1440;
                cout << "  [EVENT]   " << fmtDate(day) << " " << fmtTime(n->s - day * 1440) << "-" << fmtTime(n->e - day * 1440) << "  " << n->title << "\n";
                count++;
            } else if (k >= KEY_EXPENSE) {
                int id = k - KEY_EXPENSE;
                if (mb.ex[id - 1].deleted) continue;
                cout << "  [EXPENSE]";
                printExpense(id);
                count++;
            } else {
                if (!pl.validId(k)) continue;
                cout << "  [TASK]   ";
                printTask(k);
                count++;
            }
        }
        if (count == 0) cout << "  No matches for '" << p << "'.\n";
    }

    // =================================================================
    // 8. Undo / redo
    // =================================================================
    void undoMenu() {
        header("UNDO / REDO");
        cout << " Undo steps available: " << undoSt.size() << "   Redo steps available: " << redoSt.size() << "\n";
        cout << " 1. Undo last change\n 2. Redo\n 0. Back\n";
        int c = readInt("Choose: ", 0, 2);
        if (c == 1) {
            if (undoSt.empty()) { cout << "Nothing to undo.\n"; return; }
            Action a = undoSt.pop();
            flip(a, false);
            redoSt.push(a);
        } else if (c == 2) {
            if (redoSt.empty()) { cout << "Nothing to redo.\n"; return; }
            Action a = redoSt.pop();
            flip(a, true);
            undoSt.push(a);
        }
    }

    // apply = true re-does the action, false undoes it
    void flip(const Action& a, bool apply) {
        switch (a.type) {
        case A_TASK:
            pl.tasks[a.id - 1].deleted = !apply;
            cout << (apply ? "Redone: task #" : "Undone: task #") << a.id << (apply ? " restored.\n" : " removed.\n");
            break;
        case A_COMPLETE:
            pl.tasks[a.id - 1].done = apply;
            pl.tasks[a.id - 1].doneDay = apply ? today : 0;
            if (a.id2) { if (apply) mb.restore(a.id2); else mb.remove(a.id2); }
            cout << (apply ? "Redone: task #" : "Undone: task #") << a.id << (apply ? " marked done.\n" : " is pending again.\n");
            if (a.id2) cout << "  (its bill expense was " << (apply ? "restored" : "removed") << ")\n";
            break;
        case A_EVENT:
            pl.events[a.id - 1]->active = apply;
            cout << (apply ? "Redone: event #" : "Undone: event #") << a.id << (apply ? " restored.\n" : " removed.\n");
            break;
        case A_EXPENSE:
            if (apply) mb.restore(a.id); else mb.remove(a.id);
            cout << (apply ? "Redone: expense #" : "Undone: expense #") << a.id << (apply ? " restored.\n" : " removed.\n");
            break;
        }
    }

    // =================================================================
    // 9. Weekly report
    // =================================================================
    void reportUI() {
        header("WEEKLY REPORT (" + fmtDate(today - 6) + " to " + fmtDate(today) + ")");
        int done = 0, missed = 0, pending = 0, bills = 0;
        long long billTotal = 0;
        for (int i = 0; i < pl.tasks.size(); i++) {
            const Task& t = pl.tasks[i];
            if (t.deleted) continue;
            if (t.done && t.doneDay >= today - 6 && t.doneDay <= today) { done++; if (t.bill > 0) { bills++; billTotal += t.bill; } }
            if (!t.done) { pending++; if (t.deadline < today) missed++; }
        }
        cout << "  Tasks completed this week : " << done << "\n";
        cout << "  Bills paid this week      : " << bills << " (" << rs(billTotal) << ")\n";
        cout << "  Pending tasks             : " << pending << "\n";
        cout << "  Missed deadlines          : " << missed << "\n";
        if (missed > 0) {
            for (int i = 0; i < pl.tasks.size(); i++) {
                const Task& t = pl.tasks[i];
                if (!t.deleted && !t.done && t.deadline < today) printTask(t.id);
            }
        }
        cout << "  Spent in the last 7 days  : " << rs(mb.rangeTotal(today - 6, today)) << "\n";
        cout << "  Spent in the 7 days before: " << rs(mb.rangeTotal(today - 13, today - 7)) << "\n";
        int y, m, d;
        civilFromDays(today, y, m, d);
        long long spent = mb.monthTotal(y, m);
        if (mb.budget > 0) cout << "  Budget status             : " << rs(spent) << " of " << rs(mb.budget) << " (" << (spent * 100 / mb.budget) << "%)\n";
        else cout << "  Budget status             : no budget set\n";
        DynArray<CatTotal> cats;
        mb.topCategories(cats);
        if (!cats.empty()) cout << "  Top category (all time)   : " << cats[0].cat << " (" << rs(cats[0].total) << ")\n";
        // simple verdict
        if (missed == 0 && (mb.budget == 0 || spent <= mb.budget)) cout << "\nGreat week: no missed deadlines and spending under control.\n";
        else cout << "\nTip: use the Day Optimizer to catch up on overdue tasks.\n";
    }

    // =================================================================
    // 11. Settings and demo data
    // =================================================================
    void settingsMenu() {
        for (;;) {
            header("SETTINGS");
            cout << " Today is " << fmtDate(today) << ", day runs " << fmtTime(wakeS) << "-" << fmtTime(wakeE) << "\n";
            cout << " 1. Change today's date (useful for demos)\n 2. Change waking hours\n"
                    " 3. Load demo data\n 4. Statistics\n 0. Back\n";
            int c = readInt("Choose: ", 0, 4);
            if (c == 0) return;
            if (c == 1) today = readDay("Today's date (YYYY-MM-DD, blank = real date): ", todayDayNumber(), todayDayNumber());
            else if (c == 2) {
                int s = readTimeOfDay("Day starts at (HH:MM): ");
                int e = readTimeOfDay("Day ends at (HH:MM): ");
                if (e - s < 60) cout << "The day must be at least one hour long.\n";
                else { wakeS = s; wakeE = e; }
            } else if (c == 3) loadDemo();
            else if (c == 4) {
                int t = 0, ev = 0, ex = 0;
                for (int i = 0; i < pl.tasks.size(); i++) if (!pl.tasks[i].deleted) t++;
                for (int i = 0; i < pl.events.size(); i++) if (pl.events[i]->active) ev++;
                for (int i = 0; i < mb.ex.size(); i++) if (!mb.ex[i].deleted) ex++;
                cout << " Tasks: " << t << "  Events: " << ev << "  Expenses: " << ex << "  Groups: " << groups.size()
                     << "  Recurring bills: " << pl.bills.size() << "\n";
            }
        }
    }

    void loadDemo() {
        DynArray<int> none, d1;
        int a = createTask("Finish OS report", today + 2, 120, 5, none, 0);
        d1.push(a);
        createTask("Submit OS report", today + 3, 15, 5, d1, 0);
        createTask("DSA lab project coding", today + 5, 180, 5, none, 0);
        createTask("Revise Economics notes", today + 1, 90, 4, none, 0);
        createTask("Buy groceries", today + 1, 45, 2, none, 0);
        createTask("Call family", today, 30, 3, none, 0);
        createTask("Gym workout", today, 60, 2, none, 0);
        createTask("Prepare presentation slides", today + 4, 105, 4, none, 0);
        createTask("Pay hostel fee", today + 6, 15, 5, none, 15000);
        createEvent("Data Structures class", today * 1440 + 9 * 60, today * 1440 + 10 * 60 + 30);
        createEvent("Economics class", today * 1440 + 11 * 60, today * 1440 + 12 * 60 + 30);
        createEvent("DSA Lab", today * 1440 + 14 * 60, today * 1440 + 16 * 60);
        createEvent("Study group", (today + 1) * 1440 + 15 * 60, (today + 1) * 1440 + 17 * 60);
        const char* cats[] = { "food", "transport", "books", "food", "snacks" };
        const char* descs[] = { "Lunch at cafe", "Uber to campus", "Photocopies and notes", "Dinner", "Tea and samosa" };
        int amts[] = { 450, 380, 700, 620, 150 };
        for (int i = 0; i < 25; i++) {
            int k = i % 5;
            createExpense(today - i, cats[k], amts[k] + (i * 37) % 120, descs[k]);
        }
        mb.budget = 20000;
        Group g;
        g.name = "Hostel Trip";
        const char* names[] = { "Zahra", "Maria", "Ayesha", "Sara" };
        for (int i = 0; i < 4; i++) { g.members.push(names[i]); g.balance.push(0); }
        DynArray<int> all, some;
        for (int i = 0; i < 4; i++) all.push(i);
        some.push(0); some.push(1); some.push(3);
        g.addPayment(0, 8000, all, "hotel");
        g.addPayment(1, 3600, all, "food");
        g.addPayment(2, 1200, all, "transport");
        g.addPayment(3, 1500, some, "tickets");
        groups.push(g);
        Bill b1; b1.name = "Internet"; b1.amount = 2500; b1.dom = 5;
        Bill b2; b2.name = "Mobile Package"; b2.amount = 800; b2.dom = 10;
        pl.bills.push(b1);
        pl.bills.push(b2);
        cout << "Demo data loaded: tasks, calendar events, 25 expenses, a budget, a trip group and two recurring bills.\n";
    }

    // =================================================================
    // Saving and loading
    // =================================================================
    string fileName() const { return "lifepilot_" + user + ".dat"; }

    void save() {
        ofstream f(fileName().c_str());
        if (!f) return;
        f << "LIFEPILOT1\n";
        f << "BUDGET|" << mb.budget << "\n";
        f << "WAKE|" << wakeS << "|" << wakeE << "\n";
        for (int i = 0; i < pl.tasks.size(); i++) {
            const Task& t = pl.tasks[i];
            f << "T|" << t.id << "|" << clean(t.title) << "|" << t.deadline << "|" << t.dur << "|" << t.prio << "|"
              << t.done << "|" << t.deleted << "|" << t.doneDay << "|" << t.bill << "|";
            for (int k = 0; k < t.deps.size(); k++) f << (k ? "," : "") << t.deps[k];
            f << "\n";
        }
        for (int i = 0; i < pl.events.size(); i++) {
            IntervalTree::Node* n = pl.events[i];
            f << "V|" << n->id << "|" << clean(n->title) << "|" << n->s << "|" << n->e << "|" << n->active << "\n";
        }
        for (int i = 0; i < mb.ex.size(); i++) {
            const Expense& e = mb.ex[i];
            f << "X|" << e.id << "|" << e.day << "|" << clean(e.cat) << "|" << e.amt << "|" << clean(e.desc) << "|" << e.deleted << "\n";
        }
        pl.bills.forEach([&f](const Bill& b) { f << "R|" << clean(b.name) << "|" << b.amount << "|" << b.dom << "\n"; });
        for (int i = 0; i < groups.size(); i++) {
            const Group& g = groups[i];
            f << "G|" << clean(g.name) << "|";
            for (int k = 0; k < g.members.size(); k++) f << (k ? "," : "") << g.members[k];
            f << "|";
            for (int k = 0; k < g.balance.size(); k++) f << (k ? "," : "") << g.balance[k];
            f << "|" << g.naiveDebts << "\n";
            for (int k = 0; k < g.history.size(); k++) f << "H|" << i << "|" << clean(g.history[k]) << "\n";
        }
    }

    bool load() {
        ifstream f(fileName().c_str());
        if (!f) return false;
        string line;
        std::getline(f, line);
        if (trim(line) != "LIFEPILOT1") return false;
        while (std::getline(f, line)) {
            line = trim(line);
            if (line.empty()) continue;
            DynArray<string> p;
            splitStr(line, '|', p);
            const string& k = p[0];
            if (k == "BUDGET" && p.size() >= 2) mb.budget = atoll(p[1].c_str());
            else if (k == "WAKE" && p.size() >= 3) { wakeS = atoi(p[1].c_str()); wakeE = atoi(p[2].c_str()); }
            else if (k == "T" && p.size() >= 11) {
                DynArray<int> deps;
                if (!p[10].empty()) {
                    DynArray<string> d;
                    splitStr(p[10], ',', d);
                    for (int i = 0; i < d.size(); i++) deps.push(atoi(d[i].c_str()));
                }
                int id = createTask(p[2], atoi(p[3].c_str()), atoi(p[4].c_str()), atoi(p[5].c_str()), deps, atoll(p[9].c_str()));
                Task& t = pl.tasks[id - 1];
                t.done = p[6] == "1";
                t.deleted = p[7] == "1";
                t.doneDay = atoi(p[8].c_str());
            } else if (k == "V" && p.size() >= 6) {
                int id = createEvent(p[2], atoi(p[3].c_str()), atoi(p[4].c_str()));
                pl.events[id - 1]->active = p[5] == "1";
            } else if (k == "X" && p.size() >= 7) {
                Expense e;
                e.id = mb.ex.size() + 1;
                e.day = atoi(p[2].c_str());
                e.cat = p[3];
                e.amt = atoll(p[4].c_str());
                e.desc = p[5];
                e.deleted = p[6] == "1";
                mb.load(e);
                indexText(e.desc, KEY_EXPENSE + e.id);
                indexText(e.cat, KEY_EXPENSE + e.id);
            } else if (k == "R" && p.size() >= 4) {
                Bill b; b.name = p[1]; b.amount = atoll(p[2].c_str()); b.dom = atoi(p[3].c_str());
                pl.bills.push(b);
            } else if (k == "G" && p.size() >= 5) {
                Group g;
                g.name = p[1];
                DynArray<string> m, b;
                splitStr(p[2], ',', m);
                splitStr(p[3], ',', b);
                for (int i = 0; i < m.size(); i++) { g.members.push(m[i]); g.balance.push(i < b.size() ? atoll(b[i].c_str()) : 0); }
                g.naiveDebts = atoi(p[4].c_str());
                groups.push(g);
            } else if (k == "H" && p.size() >= 3) {
                int gi = atoi(p[1].c_str());
                if (gi >= 0 && gi < groups.size()) groups[gi].history.push(p[2]);
            }
        }
        return true;
    }

    // =================================================================
    // Main loop
    // =================================================================
    void run() {
        cout << "\n  ==========================================\n"
                "   LifePilot - your smart daily life manager\n"
                "  ==========================================\n";
        string name = ask("\nYour name (used for your save file): ");
        for (size_t i = 0; i < name.size(); i++) {
            char c = name[i];
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) user += (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
        }
        if (user.empty()) user = "guest";
        if (load()) cout << "Welcome back, " << name << "! Your data was loaded.\n";
        else cout << "Hello, " << name << "! Starting a new profile. (Settings > Load demo data shows everything quickly.)\n";
        for (;;) {
            header("MAIN MENU   (today: " + fmtDate(today) + ")");
            cout << " 1. Tasks & Planner\n 2. Calendar\n 3. Day Optimizer\n 4. Expenses & Budget\n"
                    " 5. Group Expense Splitter\n 6. Reminders & Bills\n 7. Search\n 8. Undo / Redo\n"
                    " 9. Weekly Report\n10. Stress test (benchmark)\n11. Settings\n 0. Save & Exit\n";
            int c = readInt("Choose: ", 0, 11);
            if (c == 0) break;
            switch (c) {
            case 1: taskMenu(); break;
            case 2: calendarMenu(); break;
            case 3: optimizerUI(); break;
            case 4: expenseMenu(); break;
            case 5: groupMenu(); break;
            case 6: reminderMenu(); break;
            case 7: searchUI(); break;
            case 8: undoMenu(); break;
            case 9: reportUI(); break;
            case 10: bench::run(); break;
            case 11: settingsMenu(); break;
            }
            save();
        }
        save();
        cout << "\nSaved to " << fileName() << ". Goodbye!\n";
    }
};

int main() {
    App* app = new App();
    try {
        app->run();
    } catch (const EndOfInput&) {
        app->save();
        cout << "\n(input ended) Saved.\n";
    }
    delete app;
    return 0;
}
