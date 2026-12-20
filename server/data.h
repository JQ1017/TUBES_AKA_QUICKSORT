// Membaca dataset asli Indonesian News Title Dataset (Kaggle).
// Kolom CSV: date,url,title,category
#pragma once
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "quicksort.h"

using namespace std;

struct Dataset {
    vector<string> titles;
    vector<long long> ts;
    vector<int> sc;
    vector<Item> items;
    vector<string> urls, categories;
};

struct Article {
    string date, url, title, category;
    long long ts;
};

inline string lower(string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

inline vector<string> parseCsvLine(const string& line) {
    vector<string> fields;
    string cur;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else quoted = !quoted;
        } else if (c == ',' && !quoted) {
            fields.push_back(cur); cur.clear();
        } else cur += c;
    }
    fields.push_back(cur);
    return fields;
}

inline long long dateToMinutes(const string& s) {
    int m=1,d=1,y=1970;
    if (sscanf(s.c_str(), "%d/%d/%d", &m, &d, &y) != 3) {
        if (sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return 0;
    }
    return (((long long)y * 10000 + m * 100 + d) * 1440);
}

inline string fmtDate(long long tsMin) {
    long long v = tsMin / 1440;
    int d = (int)(v % 100), m = (int)((v / 100) % 100), y = (int)(v / 10000);
    char buf[32]; snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    return buf;
}

inline const vector<Article>& loadArticles() {
    static vector<Article> articles;
    static bool loaded = false;
    if (loaded) return articles;
    ifstream in("data/indonesian-news-title.csv");
    if (!in) throw runtime_error("Dataset tidak ditemukan: data/indonesian-news-title.csv");
    string line;
    getline(in, line); // header
    while (getline(in, line)) {
        auto f = parseCsvLine(line);
        if (f.size() < 4 || f[2].empty()) continue;
        Article a{f[0], f[1], f[2], f[3], dateToMinutes(f[0])};
        articles.push_back(move(a));
    }
    loaded = true;
    if (articles.empty()) throw runtime_error("Dataset CSV kosong atau format kolom tidak sesuai.");
    return articles;
}

inline int countOcc(const string& text, const string& kw) {
    if (kw.empty()) return 0;
    int c = 0; size_t pos = 0;
    while ((pos = text.find(kw, pos)) != string::npos) { c++; pos += kw.size(); }
    return c;
}

// scen: random | sorted | nearly | reversed ; by: date | kw
inline Dataset generate(int n, const string& scen, const string& by, const string& kwRaw) {
    const auto& source = loadArticles();
    n = max(1, min(n, (int)source.size()));
    Dataset d;
    d.titles.reserve(n); d.ts.reserve(n); d.sc.reserve(n);
    d.urls.reserve(n); d.categories.reserve(n); d.items.reserve(n);
    const string kw = lower(kwRaw);
    for (int i = 0; i < n; ++i) {
        const auto& a = source[i];
        int score = countOcc(lower(a.title), kw);
        d.titles.push_back(a.title); d.ts.push_back(a.ts); d.sc.push_back(score);
        d.urls.push_back(a.url); d.categories.push_back(a.category);
        // Tambahkan indeks sebagai tie-breaker agar urutan kunci deterministik.
        long long key = by == "date"
            ? a.ts * 100000LL + i
            : -(long long)score * 10000000000000000LL + a.ts * 100000LL + i;
        d.items.push_back({key, i});
    }

    mt19937_64 rng(20261220ULL + (unsigned long long)n);
    if (scen == "random") {
        shuffle(d.items.begin(), d.items.end(), rng);
    } else {
        sort(d.items.begin(), d.items.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        if (scen == "reversed") reverse(d.items.begin(), d.items.end());
        if (scen == "nearly" && n > 1) {
            int swaps = max(1, n / 100);
            for (int i = 0; i < swaps; ++i) {
                uniform_int_distribution<int> pick(0, n - 1);
                swap(d.items[pick(rng)], d.items[pick(rng)]);
            }
        }
    }
    return d;
}
