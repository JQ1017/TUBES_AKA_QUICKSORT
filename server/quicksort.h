// Algoritma Quick Sort (rekursif & iteratif) + pengukuran waktu.
// Kedua versi memakai fungsi partisi yang sama.
#pragma once
#include <vector>
#include <chrono>
#include <algorithm>

using namespace std;

struct Item { long long k; int id; };          // k = kunci urut, id = indeks artikel

enum class Pivot { Last, Median3, Random };

namespace qs {

inline unsigned long long rs = 88172645463325252ULL;   // xorshift untuk pivot acak
inline unsigned long long rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

// Partisi Lomuto
inline int partition(Item* a, int lo, int hi, Pivot pv) {
    if (pv != Pivot::Last) {
        int m;
        if (pv == Pivot::Random) {
            m = lo + (int)(rnd() % (unsigned long long)(hi - lo + 1));
        } else {
            int mid = lo + (hi - lo) / 2;
            long long x = a[lo].k, y = a[mid].k, z = a[hi].k;
            m = ((x <= y && y <= z) || (z <= y && y <= x)) ? mid
              : ((y <= x && x <= z) || (z <= x && x <= y)) ? lo : hi;
        }
        swap(a[m], a[hi]);
    }
    long long p = a[hi].k;
    int i = lo - 1;
    for (int j = lo; j < hi; j++)
        if (a[j].k <= p) { ++i; swap(a[i], a[j]); }
    swap(a[i + 1], a[hi]);
    return i + 1;
}

// Versi REKURSIF
inline void recursive(Item* a, int lo, int hi, Pivot pv) {
    if (lo < hi) {
        int p = partition(a, lo, hi, pv);
        recursive(a, lo, p - 1, pv);
        recursive(a, p + 1, hi, pv);
    }
}

// Versi ITERATIF (stack eksplisit)
inline void iterative(Item* a, int n, Pivot pv) {
    vector<int> st;
    st.push_back(0); st.push_back(n - 1);
    while (!st.empty()) {
        int hi = st.back(); st.pop_back();
        int lo = st.back(); st.pop_back();
        if (lo < hi) {
            int p = partition(a, lo, hi, pv);
            st.push_back(lo);    st.push_back(p - 1);
            st.push_back(p + 1); st.push_back(hi);
        }
    }
}

inline bool isSorted(const vector<Item>& a) {
    for (size_t i = 1; i < a.size(); i++) if (a[i - 1].k > a[i].k) return false;
    return true;
}

// Rata-rata waktu (ms) dari `reps` kali eksekusi pada salinan data.
template <class F>
double measure(F fn, const vector<Item>& base, int reps, bool& ok) {
    double total = 0;
    for (int r = 0; r < reps; r++) {
        vector<Item> c = base;                       // salinan tidak ikut diukur
        auto t0 = chrono::steady_clock::now();
        fn(c);
        auto t1 = chrono::steady_clock::now();
        total += chrono::duration<double, milli>(t1 - t0).count();
        if (r == 0) ok = isSorted(c);
    }
    return total / reps;
}

} // namespace qs
