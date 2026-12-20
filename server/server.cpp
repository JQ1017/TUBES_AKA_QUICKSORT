// SortLab: server HTTP mini + API benchmark Quick Sort (C++17, tanpa library luar).
// - Menyajikan file statis dari folder "web/"
// - GET /api/run?n=..&scen=..&by=..&pv=..&kw=..&it=1&rec=1&top=1  -> JSON hasil pengukuran
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <functional>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  typedef SOCKET sock_t;
  #define CLOSESOCK closesocket
  #define BAD_SOCK INVALID_SOCKET
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <signal.h>
  #include <pthread.h>
  typedef int sock_t;
  #define CLOSESOCK close
  #define BAD_SOCK (-1)
#endif
#ifndef MSG_NOSIGNAL
  #define MSG_NOSIGNAL 0
#endif

#include "quicksort.h"
#include "data.h"

using namespace std;

// ---------- Jalankan fungsi dengan stack besar (rekursi dalam pada kasus terburuk) ----------
#ifndef _WIN32
static void* trampoline(void* p) { (*(const function<void()>*)p)(); return nullptr; }
#endif
static void runBigStack(const function<void()>& f) {
#ifdef _WIN32
    f();   // ukuran stack diatur saat link: -Wl,--stack,33554432
#else
    pthread_attr_t at; pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 64u * 1024 * 1024);
    pthread_t th;
    if (pthread_create(&th, &at, trampoline, (void*)&f) != 0) { f(); return; }
    pthread_join(th, nullptr);
#endif
}

// ---------- Util string ----------
static string urlDecode(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
            o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2;
        } else if (s[i] == '+') o += ' ';
        else o += s[i];
    }
    return o;
}
static string jsonEsc(const string& s) {
    string o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if ((unsigned char)c >= 32) o += c;
    }
    return o;
}

// ---------- API benchmark ----------
static string apiRun(const map<string, string>& q) {
    auto get = [&](const char* k, const char* d) { auto it = q.find(k); return it == q.end() ? string(d) : it->second; };
    int n = atoi(get("n", "1000").c_str());
    const int dataCount = (int)loadArticles().size();
    if (n < 1) n = 1;
    if (n > dataCount) n = dataCount;
    string scen = get("scen", "random"), by = get("by", "date"), pvs = get("pv", "last"), kw = get("kw", "pemerintah");
    bool useIt = get("it", "1") == "1", useRec = get("rec", "1") == "1", wantTop = get("top", "0") == "1";
    int requestedReps = atoi(get("reps", "0").c_str());
    if (requestedReps < 0) requestedReps = 0;
    if (requestedReps > 30) requestedReps = 30;
    Pivot pv = pvs == "median3" ? Pivot::Median3 : pvs == "random" ? Pivot::Random : Pivot::Last;

    static mutex mu;                       // satu benchmark pada satu waktu agar pengukuran adil
    lock_guard<mutex> lk(mu);
    string out;

    runBigStack([&] {
        Dataset ds = generate(n, scen, by, kw);
        int reps = requestedReps > 0 ? requestedReps : (n <= 1000 ? 30 : n <= 10000 ? 5 : 2);
        bool itOk = true, recOk = true;
        double ti = -1, tr = -1;
        if (useIt)  ti = qs::measure([&](vector<Item>& a) { qs::iterative(a.data(), (int)a.size(), pv); }, ds.items, reps, itOk);
        if (useRec) tr = qs::measure([&](vector<Item>& a) { qs::recursive(a.data(), 0, (int)a.size() - 1, pv); }, ds.items, reps, recOk);

        char b[64];
        auto num = [&](double v) { if (v < 0) return string("null"); snprintf(b, sizeof b, "%.6f", v); return string(b); };
        out = "{\"n\":" + to_string(n) + ",\"it\":" + num(ti) + ",\"rec\":" + num(tr) +
              ",\"itOk\":" + (itOk ? "true" : "false") + ",\"recOk\":" + (recOk ? "true" : "false") + ",\"top\":[";
        if (wantTop) {
            vector<Item> c = ds.items;
            qs::iterative(c.data(), (int)c.size(), Pivot::Median3);
            for (int i = 0; i < 5 && i < n; i++) {
                int id = c[i].id;
                if (i) out += ",";
                out += "{\"t\":\"" + jsonEsc(ds.titles[id]) + "\",\"d\":\"" + fmtDate(ds.ts[id]) + "\",\"sc\":" + to_string(ds.sc[id]) + "}";
            }
        }
        out += "]}";
    });
    return out;
}

// ---------- Informasi dataset ----------
static string apiInfo() {
    int total = (int)loadArticles().size();
    return "{\"totalArticles\":" + to_string(total) + "}";
}

// ---------- HTTP ----------
static void sendAll(sock_t fd, const char* d, size_t n) {
    while (n > 0) {
        int w = (int)send(fd, d, (int)n, MSG_NOSIGNAL);
        if (w <= 0) return;
        d += w; n -= (size_t)w;
    }
}
static void respond(sock_t fd, int code, const char* status, const string& ctype, const string& body) {
    string h = "HTTP/1.1 " + to_string(code) + " " + status + "\r\nContent-Type: " + ctype +
        "\r\nContent-Length: " + to_string(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
    sendAll(fd, h.data(), h.size());
    sendAll(fd, body.data(), body.size());
}
static string mime(const string& p) {
    auto ends = [&](const char* e) { size_t l = strlen(e); return p.size() >= l && p.compare(p.size() - l, l, e) == 0; };
    if (ends(".html")) return "text/html; charset=utf-8";
    if (ends(".css"))  return "text/css; charset=utf-8";
    if (ends(".js"))   return "text/javascript; charset=utf-8";
    if (ends(".json")) return "application/json; charset=utf-8";
    if (ends(".svg"))  return "image/svg+xml";
    if (ends(".png"))  return "image/png";
    if (ends(".ico"))  return "image/x-icon";
    return "application/octet-stream";
}

static void handle(sock_t fd) {
#ifdef _WIN32
    DWORD tv = 5000; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
#else
    timeval tv; tv.tv_sec = 5; tv.tv_usec = 0; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
#endif
    string req; char buf[4096];
    while (req.find("\r\n\r\n") == string::npos && req.size() < 16384) {
        int r = (int)recv(fd, buf, sizeof buf, 0);
        if (r <= 0) break;
        req.append(buf, (size_t)r);
    }
    if (req.empty()) { CLOSESOCK(fd); return; }

    istringstream ls(req.substr(0, req.find("\r\n")));
    string method, target; ls >> method >> target;
    if (method != "GET") { respond(fd, 405, "Method Not Allowed", "text/plain", "Hanya GET"); CLOSESOCK(fd); return; }

    string path = target, query;
    size_t qm = target.find('?');
    if (qm != string::npos) { path = target.substr(0, qm); query = target.substr(qm + 1); }
    path = urlDecode(path);

    if (path == "/api/info") {
        try { respond(fd, 200, "OK", "application/json; charset=utf-8", apiInfo()); }
        catch (...) { respond(fd, 500, "Internal Server Error", "text/plain", "Dataset tidak dapat dibaca"); }
        CLOSESOCK(fd); return;
    }

    if (path == "/api/run") {
        map<string, string> q;
        istringstream qss(query); string kv;
        while (getline(qss, kv, '&')) {
            size_t e = kv.find('=');
            if (e != string::npos) q[urlDecode(kv.substr(0, e))] = urlDecode(kv.substr(e + 1));
        }
        try { respond(fd, 200, "OK", "application/json; charset=utf-8", apiRun(q)); }
        catch (...) { respond(fd, 500, "Internal Server Error", "text/plain", "Error"); }
        CLOSESOCK(fd); return;
    }

    if (path.find("..") != string::npos || path.find('\\') != string::npos) {
        respond(fd, 403, "Forbidden", "text/plain", "Forbidden"); CLOSESOCK(fd); return;
    }
    if (path.empty() || path.back() == '/') path += "index.html";
    ifstream f("web" + path, ios::binary);
    if (!f) { respond(fd, 404, "Not Found", "text/plain; charset=utf-8", "404 Tidak ditemukan: " + path); CLOSESOCK(fd); return; }
    stringstream ss; ss << f.rdbuf();
    respond(fd, 200, "OK", mime(path), ss.str());
    CLOSESOCK(fd);
}

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : 8000;
    bool openBrowser = !(argc > 2 && string(argv[2]) == "--no-browser");

    if (!ifstream("web/index.html")) {
        fprintf(stderr, "Folder 'web' tidak ditemukan. Jalankan program ini dari folder proyek (yang berisi folder web dan server).\n");
        return 1;
    }
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
#ifndef _WIN32
    int yes = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof yes);
#endif
    sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(ls, (sockaddr*)&a, sizeof a) != 0 || listen(ls, 64) != 0) {
        fprintf(stderr, "Gagal membuka port %d (mungkin sudah dipakai). Coba: sortlab 8080\n", port);
        return 1;
    }
    printf("SortLab berjalan di http://localhost:%d  (Ctrl+C untuk berhenti)\n", port);
    fflush(stdout);

    if (openBrowser) {
        string url = "http://localhost:" + to_string(port);
#ifdef _WIN32
        if (system(("start \"\" " + url).c_str()) != 0) {}
#elif defined(__APPLE__)
        if (system(("open " + url + " >/dev/null 2>&1 &").c_str()) != 0) {}
#else
        if (system(("xdg-open " + url + " >/dev/null 2>&1 &").c_str()) != 0) {}
#endif
    }
    for (;;) {
        sock_t c = accept(ls, nullptr, nullptr);
        if (c == BAD_SOCK) continue;
        thread(handle, c).detach();
    }
}
