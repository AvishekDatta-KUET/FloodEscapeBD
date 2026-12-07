#pragma once
#include <cstddef>

struct OpCounters
{
    long long bfs = 0, dfs = 0, dijkstra = 0, heap = 0, sortCmp = 0, sortSwap = 0,
              bst = 0, bit = 0, expr = 0, topo = 0;
    long long total() const
    {
        return bfs + dfs + dijkstra + heap + sortCmp + sortSwap + bst + bit + expr + topo;
    }
};
extern OpCounters g_ops;

//Array
template <class T>
class DynArray
{
    T* a_ = nullptr;
    int n_ = 0, cap_ = 0;
    void reserve(int want)
    {
        if (want <= cap_) return;
        int nc = cap_ == 0 ? 8 : cap_ * 2;
        if (nc < want) nc = want;
        if (nc < 8) nc = 8;
        T* b = new T[nc];
        for (int i = 0; a_ && i < n_; ++i) b[i] = a_[i];
        delete[] a_;
        a_ = b;
        cap_ = nc;
    }
    void copyFrom(const DynArray& o)
    {
        reserve(o.n_);
        for (int i = 0; i < o.n_; ++i) a_[i] = o.a_[i];
        n_ = o.n_;
    }
public:
    DynArray() {}
    DynArray(const DynArray& o)
    {
        copyFrom(o);
    }
    DynArray(DynArray&& o) noexcept : a_(o.a_), n_(o.n_), cap_(o.cap_)
    {
        o.a_ = nullptr;
        o.n_ = o.cap_ = 0;
    }
    DynArray& operator=(const DynArray& o)
    {
        if (this != &o)
        {
            n_ = 0;
            copyFrom(o);
        }
        return *this;
    }
    DynArray& operator=(DynArray&& o) noexcept
    {
        if (this != &o)
        {
            delete[] a_;
            a_ = o.a_;
            n_ = o.n_;
            cap_ = o.cap_;
            o.a_ = nullptr;
            o.n_ = o.cap_ = 0;
        }
        return *this;
    }
    ~DynArray()
    {
        delete[] a_;
    }

    void push(const T& v)
    {
        if (n_ == cap_) reserve(n_ + 1);
        a_[n_++] = v;
    }
    void pop()
    {
        --n_;
    }
    T& back()
    {
        return a_[n_ - 1];
    }
    T& operator[](int i)
    {
        return a_[i];
    }
    const T& operator[](int i) const
    {
        return a_[i];
    }
    int size() const
    {
        return n_;
    }
    bool empty() const
    {
        return n_ == 0;
    }
    void clear()
    {
        n_ = 0;
    }
    T* data()
    {
        return a_;
    }
    const T* data() const
    {
        return a_;
    }
    void resize(int n, const T& fill)
    {
        reserve(n);
        for (int i = n_; i < n; ++i) a_[i] = fill;
        n_ = n;
    }
};

// Stack

template <class T>
class Stack
{
    DynArray<T> d_;
public:
    void push(const T& v)
    {
        d_.push(v);
    }
    T pop()
    {
        T v = d_.back();
        d_.pop();
        return v;
    }
    T& top()
    {
        return d_.back();
    }
    bool empty() const
    {
        return d_.empty();
    }
    int size() const
    {
        return d_.size();
    }
    T& at(int i)
    {
        return d_[i];
    }
    void clear()
    {
        d_.clear();
    }
};

//-Queue
template <class T>
class Queue
{
    DynArray<T> buf_;
    int head_ = 0, count_ = 0;
    void growBuf()
    {
        DynArray<T> nb;
        nb.resize(buf_.size() * 2, T());
        for (int i = 0; i < count_; ++i) nb[i] = at(i);
        buf_ = nb;
        head_ = 0;
    }
public:
    Queue()
    {
        buf_.resize(16, T());
    }
    void enqueue(const T& v)
    {
        if (count_ == buf_.size()) growBuf();
        buf_[(head_ + count_) % buf_.size()] = v;
        ++count_;
    }
    T dequeue()
    {
        T v = buf_[head_];
        head_ = (head_ + 1) % buf_.size();
        --count_;
        return v;
    }
    T& front()
    {
        return buf_[head_];
    }
    bool empty() const
    {
        return count_ == 0;
    }
    int size() const
    {
        return count_;
    }
    void clear()
    {
        head_ = 0;
        count_ = 0;
    }
    T& at(int i)
    {
        return buf_[(head_ + i) % buf_.size()];
    }
};

// Singly linked list
template <class T>
class SinglyLinkedList
{
public:
    struct Node
    {
        T val;
        Node* next;
    };
private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int n_ = 0;
public:
    SinglyLinkedList() {}
    SinglyLinkedList(const SinglyLinkedList& o)
    {
        for (Node* p = o.head_; p; p = p->next) pushBack(p->val);
    }
    SinglyLinkedList& operator=(const SinglyLinkedList& o)
    {
        if (this != &o)
        {
            clear();
            for (Node* p = o.head_; p; p = p->next) pushBack(p->val);
        }
        return *this;
    }
    ~SinglyLinkedList()
    {
        clear();
    }
    void pushBack(const T& v)
    {
        Node* nd = new Node{v, nullptr};
        if (tail_) tail_->next = nd;
        else head_ = nd;
        tail_ = nd;
        ++n_;
    }
    void pushFront(const T& v)
    {
        Node* nd = new Node{v, head_};
        head_ = nd;
        if (!tail_) tail_ = nd;
        ++n_;
    }
    T popFront()
    {
        Node* p = head_;
        T v = p->val;
        head_ = p->next;
        if (!head_) tail_ = nullptr;
        delete p;
        --n_;
        return v;
    }
    void clear()
    {
        while (head_) popFront();
    }
    Node* head() const
    {
        return head_;
    }
    int size() const
    {
        return n_;
    }
    bool empty() const
    {
        return n_ == 0;
    }
};

//Circular linked list

template <class T>
class CircularLinkedList
{
public:
    struct Node
    {
        T val;
        Node* next;
    };
private:
    Node* tail_ = nullptr;
    Node* cur_ = nullptr;
    int n_ = 0;
public:
    CircularLinkedList() {}
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;
    ~CircularLinkedList()
    {
        clear();
    }
    void insert(const T& v)
    {
        Node* nd = new Node{v, nullptr};
        if (!tail_)
        {
            nd->next = nd;
            tail_ = nd;
            cur_ = nd;
        }
        else
        {
            nd->next = tail_->next;
            tail_->next = nd;
            tail_ = nd;
        }
        ++n_;
    }
    T& current()
    {
        return cur_->val;
    }
    void advance()
    {
        if (cur_) cur_ = cur_->next;
    }
    T& at(int i)
    {
        Node* p = tail_->next;    // 0 = head
        while (i-- > 0) p = p->next;
        return p->val;
    }
    int size() const
    {
        return n_;
    }
    bool empty() const
    {
        return n_ == 0;
    }
    void clear()
    {
        if (!tail_) return;
        Node* p = tail_->next;
        tail_->next = nullptr;
        while (p)
        {
            Node* q = p->next;
            delete p;
            p = q;
        }
        tail_ = cur_ = nullptr;
        n_ = 0;
    }
};

//Doubly linked list


template <class T>
class DoublyLinkedList
{
public:
    struct Node
    {
        T val;
        Node* prev;
        Node* next;
    };
private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int n_ = 0;
public:
    DoublyLinkedList() {}
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    ~DoublyLinkedList()
    {
        clear();
    }
    Node* pushBack(const T& v)
    {
        Node* nd = new Node{v, tail_, nullptr};
        if (tail_) tail_->next = nd;
        else head_ = nd;
        tail_ = nd;
        ++n_;
        return nd;
    }
    void popFront()
    {
        if (!head_) return;
        Node* p = head_;
        head_ = p->next;
        if (head_) head_->prev = nullptr;
        else tail_ = nullptr;
        delete p;
        --n_;
    }
    void truncateAfter(Node* p)
    {
        while (tail_ && tail_ != p)
        {
            Node* t = tail_;
            tail_ = t->prev;
            if (tail_) tail_->next = nullptr;
            else head_ = nullptr;
            delete t;
            --n_;
        }
    }
    void clear()
    {
        while (head_) popFront();
    }
    Node* head() const
    {
        return head_;
    }
    Node* tail() const
    {
        return tail_;
    }
    int size() const
    {
        return n_;
    }
};

//heap

template <class T, class Cmp>
class Heap
{
    DynArray<T> d_;
    Cmp cmp_;
    void swapAt(int i, int j)
    {
        T t = d_[i];
        d_[i] = d_[j];
        d_[j] = t;
    }
public:
    void push(const T& v)
    {
        d_.push(v);
        int i = d_.size() - 1;
        while (i > 0)
        {
            int p = (i - 1) / 2;
            ++g_ops.heap;
            if (cmp_(d_[i], d_[p]))
            {
                swapAt(i, p);
                i = p;
            }
            else break;
        }
    }
    T pop()
    {
        T top = d_[0];
        d_[0] = d_.back();
        d_.pop();
        int n = d_.size(), i = 0;
        while (true)
        {
            int l = 2 * i + 1, r = l + 1, best = i;
            if (l < n)
            {
                ++g_ops.heap;
                if (cmp_(d_[l], d_[best])) best = l;
            }
            if (r < n)
            {
                ++g_ops.heap;
                if (cmp_(d_[r], d_[best])) best = r;
            }
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
        return top;
    }
    const T& top() const
    {
        return d_[0];
    }
    bool empty() const
    {
        return d_.empty();
    }
    int size() const
    {
        return d_.size();
    }
    void clear()
    {
        d_.clear();
    }
    const T& at(int i) const
    {
        return d_[i];
    }
};

//BST
template <class K, class V>
class BST
{
public:
    struct Node
    {
        K key;
        V val;
        Node* l;
        Node* r;
    };
private:
    Node* root_ = nullptr;
    int n_ = 0;
    static void destroy(Node* p)
    {
        if (!p) return;
        destroy(p->l);
        destroy(p->r);
        delete p;
    }
    static int heightOf(Node* p)
    {
        if (!p) return 0;
        int a = heightOf(p->l), b = heightOf(p->r);
        return 1 + (a > b ? a : b);
    }
    template <class F> static void walk(Node* p, F& f)
    {
        if (!p) return;
        walk(p->l, f);
        f(p->key, p->val);
        walk(p->r, f);
    }
public:
    BST() {}
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST()
    {
        destroy(root_);
    }
    void clear()
    {
        destroy(root_);
        root_ = nullptr;
        n_ = 0;
    }
    void insert(const K& k, const V& v)
    {
        Node** pp = &root_;
        while (*pp)
        {
            ++g_ops.bst;
            if (k == (*pp)->key)
            {
                (*pp)->val = v;
                return;
            }
            pp = (k < (*pp)->key) ? &(*pp)->l : &(*pp)->r;
        }
        *pp = new Node{k, v, nullptr, nullptr};
        ++n_;
    }
    Node* find(const K& k, DynArray<K>* trace = nullptr) const
    {
        Node* p = root_;
        while (p)
        {
            ++g_ops.bst;
            if (trace) trace->push(p->key);
            if (k == p->key) return p;
            p = (k < p->key) ? p->l : p->r;
        }
        return nullptr;
    }
    Node* ceiling(const K& k) const
    {
        Node* p = root_;
        Node* best = nullptr;
        while (p)
        {
            ++g_ops.bst;
            if (p->key == k) return p;
            if (k < p->key)
            {
                best = p;
                p = p->l;
            }
            else p = p->r;
        }
        return best;
    }
    template <class F> void inorder(F f) const
    {
        walk(root_, f);
    }
    int height() const
    {
        return heightOf(root_);
    }
    int size() const
    {
        return n_;
    }
};

//BIT

class FenwickTree
{
    DynArray<long long> t_;
    int n_ = 0;
public:
    void init(int n)
    {
        n_ = n;
        t_.clear();
        t_.resize(n + 1, 0);
    }
    void update(int i, long long delta)
    {
        for (++i; i <= n_; i += i & -i)
        {
            t_[i] += delta;
            ++g_ops.bit;
        }
    }
    long long prefix(int i) const
    {
        long long s = 0;
        for (++i; i > 0; i -= i & -i)
        {
            s += t_[i];
            ++g_ops.bit;
        }
        return s;
    }
    long long range(int l, int r) const
    {
        return prefix(r) - (l > 0 ? prefix(l - 1) : 0);
    }
    long long total() const
    {
        return n_ > 0 ? prefix(n_ - 1) : 0;
    }
};

// Sorts

struct SortStats
{
    long long cmp = 0, swp = 0;
};

template <class T, class Less>
SortStats bubbleSort(T* a, int n, Less less)
{
    SortStats s;
    bool swapped = true;
    for (int i = 0; i < n - 1 && swapped; ++i)
    {
        swapped = false;
        for (int j = 0; j < n - 1 - i; ++j)
        {
            ++s.cmp;
            if (less(a[j + 1], a[j]))
            {
                T t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
                ++s.swp;
                swapped = true;
            }
        }
    }
    g_ops.sortCmp += s.cmp;
    g_ops.sortSwap += s.swp;
    return s;
}

template <class T, class Less>
SortStats selectionSort(T* a, int n, Less less)
{
    SortStats s;
    for (int i = 0; i < n - 1; ++i)
    {
        int m = i;
        for (int j = i + 1; j < n; ++j)
        {
            ++s.cmp;
            if (less(a[j], a[m])) m = j;
        }
        if (m != i)
        {
            T t = a[i];
            a[i] = a[m];
            a[m] = t;
            ++s.swp;
        }
    }
    g_ops.sortCmp += s.cmp;
    g_ops.sortSwap += s.swp;
    return s;
}

template <class T, class Less>
SortStats insertionSort(T* a, int n, Less less)
{
    SortStats s;
    for (int i = 1; i < n; ++i)
    {
        T key = a[i];
        int j = i - 1;
        while (j >= 0)
        {
            ++s.cmp;
            if (less(key, a[j]))
            {
                a[j + 1] = a[j];
                ++s.swp;
                --j;
            }
            else break;
        }
        a[j + 1] = key;
    }
    g_ops.sortCmp += s.cmp;
    g_ops.sortSwap += s.swp;
    return s;
}

template <class T, class Less>
void quickRec(T* a, int lo, int hi, Less& less, SortStats& s)
{
    while (lo < hi)
    {
        T pivot = a[(lo + hi) / 2];
        int i = lo, j = hi;
        while (i <= j)
        {
            while ((++s.cmp, less(a[i], pivot))) ++i;
            while ((++s.cmp, less(pivot, a[j]))) --j;
            if (i <= j)
            {
                T t = a[i];
                a[i] = a[j];
                a[j] = t;
                ++s.swp;
                ++i;
                --j;
            }
        }

        if (j - lo < hi - i)
        {
            quickRec(a, lo, j, less, s);
            lo = i;
        }
        else
        {
            quickRec(a, i, hi, less, s);
            hi = j;
        }
    }
}
template <class T, class Less>
SortStats quickSort(T* a, int n, Less less)
{
    SortStats s;
    if (n > 1) quickRec(a, 0, n - 1, less, s);
    g_ops.sortCmp += s.cmp;
    g_ops.sortSwap += s.swp;
    return s;
}

template <class T, class Less>
void mergeRec(T* a, T* tmp, int lo, int hi, Less& less, SortStats& s)
{
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeRec(a, tmp, lo, mid, less, s);
    mergeRec(a, tmp, mid, hi, less, s);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi)
    {
        ++s.cmp;
        if (less(a[j], a[i]))
        {
            tmp[k++] = a[j++];
            ++s.swp;
        }
        else tmp[k++] = a[i++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; ++k) a[k] = tmp[k];
}
template <class T, class Less>
SortStats mergeSort(T* a, int n, Less less)
{
    SortStats s;
    if (n > 1)
    {
        T* tmp = new T[n];
        mergeRec(a, tmp, 0, n, less, s);
        delete[] tmp;
    }
    g_ops.sortCmp += s.cmp;
    g_ops.sortSwap += s.swp;
    return s;
}
