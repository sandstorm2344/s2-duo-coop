#include "s2r_net.h"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace s2r;

static int fails = 0;
static void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++fails;
}
static void put(const fs::path& p, const std::string& d)
{
    std::ofstream f(p, std::ios::binary);
    f << d;
}
static std::string get(const fs::path& p)
{
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

struct LinkRun
{
    bool done = false;
    uint64_t served = 0, dropped = 0, n = 0, reask = 0;
    double secs = 0;
};

// Host -> client over a Steam-like link: a send buffer of cap bytes that drains at rate bytes/s. A send that does not fit is
// refused, as Steam's SendMessageToUser returns EResult 25 (LimitExceeded), and is lost; loss drops more on the way.
// Client -> host is instant. Returns how many chunks the host served for one package of n chunks.
static LinkRun run_link(const fs::path& dir, int win, double cap, double rate, double loss)
{
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::mt19937 rng(7);
    std::string pkg;
    for (int i = 0; i < 400 * 1100 + 123; ++i) pkg.push_back((char)(rng() & 0xFF));
    const uint32_t crc = z::crc32(pkg);
    const std::string wid = "91790000000042";
    put(dir / "sx_want.txt", wid + "\n");
    LinkRun res;
    res.n = (pkg.size() + proto::SX_CH - 1) / proto::SX_CH;
    std::deque<std::pair<double, std::string>> q;  // (time its last byte leaves, datagram)
    double qbytes = 0, busy = 0, now = 0;
    std::uniform_real_distribution<double> uni(0, 1);
    proto::SxStats hs;
    std::vector<std::string> ups;
    proto::SaveXfer::Send to_host = [&](const std::string& b) { ups.push_back(b); };
    proto::SaveXfer::Send to_client = [&](const std::string& b)
    {
        if (qbytes + (double)b.size() > cap)
        {
            res.dropped++;
            return;
        }
        busy = std::max(busy, now) + (double)b.size() / rate;
        qbytes += (double)b.size();
        q.emplace_back(busy, b);
    };
    {
        proto::SaveXfer cl(dir.wstring() + L"\\", [](const std::string&) {});
        cl.pace(win, proto::SX_RETRY);
        for (now = 0; now < 120 && !res.done; now += 0.005)
        {
            cl.tick(now, to_host);
            for (auto& u : ups)
            {
                uint8_t typ = 0;
                js::V o;
                std::string err;
                if (proto::unpack(u, typ, o, err) == proto::Unpack::ok && typ == proto::T_SXW) proto::SaveXfer::serve(wid, pkg, crc, o, to_client, hs);
            }
            ups.clear();
            while (!q.empty() && q.front().first <= now)
            {
                std::string d = std::move(q.front().second);
                qbytes -= (double)d.size();
                q.pop_front();
                if (loss > 0 && uni(rng) < loss) continue;
                cl.feed(d, to_host);
            }
            res.reask += cl.stats.reask;
            cl.stats.reask = 0;
            if (cl.stats.done)
            {
                res.done = true;
                res.secs = now;
            }
        }
    }
    res.served = hs.sent;
    res.done = res.done && get(dir / "sx_in.pkg") == pkg;
    fs::remove_all(dir, ec);
    return res;
}

int main()
{
    fs::path d = fs::temp_directory_path() / "s2r_sxreq_test";
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d);
    fs::path req = d / "sx_req.txt";
    put(req, "91760000000001\n");
    std::vector<std::string> said;
    std::vector<std::string> sent;
    proto::SaveXfer::Send send = [&](const std::string& b) { sent.push_back(b); };
    {
        proto::SaveXfer sx(d.wstring() + L"\\", [&](const std::string& s) { said.push_back(s); });
        check(!fs::exists(req), "relay start removes a request left by an earlier run");
        check(!said.empty() && said.back().find("91760000000001") != std::string::npos, "relay start says which stale request it removed");

        sx.tick(100.0, send);
        js::V o = js::V::Object();
        o.set("id", js::V::Str("91792417733373"));
        js::V r = js::V::Arr();
        js::V pr = js::V::Arr();
        pr.a.push_back(js::V::Int(0));
        pr.a.push_back(js::V::Int(63));
        r.a.push_back(pr);
        o.set("r", r);
        std::string w = proto::pack(proto::T_SXW, o);
        sx.feed(w, send);
        check(get(req).rfind("91792417733373", 0) == 0, "a client want writes sx_req.txt");
        sx.tick(105.0, send);
        sx.feed(w, send);
        sx.tick(109.0, send);
        check(fs::exists(req), "client still asking (want 4 s ago): request kept");
        sx.tick(116.0, send);
        check(!fs::exists(req), "no want for 11 s: request dropped from sx_req.txt");
        check(said.back().find("dropped") != std::string::npos, "drop is logged");

        sx.feed(w, send);
        put(req, "91799999999999\n");
        sx.tick(130.0, send);
        check(get(req) == "91799999999999\n", "a newer request written by someone else is not removed");
    }
    {
        fs::remove(req, ec);
        size_t n = said.size();
        proto::SaveXfer sx(d.wstring() + L"\\", [&](const std::string& s) { said.push_back(s); });
        check(said.size() == n, "relay start with no request file: nothing said");
    }
    {
        // Live 2026-12-15 over Steam: a 4 MB save went out as ~80000 chunks in 75 s (20x) while Steam refused sends with
        // EResult 25. Scaled down: a 128 KB send buffer at 256 KB/s. The paced receiver must stay inside the buffer.
        LinkRun a = run_link(d / "link", proto::SX_INFLIGHT, 128 * 1024, 256 * 1024, 0);
        std::printf("     paced, Steam-like link: %llu chunks, served %llu, refused %llu, asked again %llu, %.2f s\n", (unsigned long long)a.n,
                    (unsigned long long)a.served, (unsigned long long)a.dropped, (unsigned long long)a.reask, a.secs);
        check(a.done, "paced save transfer over a Steam-like link completes, package byte-identical");
        check(a.dropped == 0, "paced save transfer never overfills the link's send buffer (no EResult 25)");
        check(a.served <= a.n + a.n / 10, "paced save transfer serves at most 1.1x the package's chunks");
        check(a.secs < 5, "paced save transfer finishes in under 5 s at 256 KB/s (440 KB)");
        LinkRun b = run_link(d / "link", proto::SX_INFLIGHT, 128 * 1024, 256 * 1024, 0.05);
        std::printf("     paced, 5%% loss: %llu chunks, served %llu, refused %llu, asked again %llu, %.2f s\n", (unsigned long long)b.n,
                    (unsigned long long)b.served, (unsigned long long)b.dropped, (unsigned long long)b.reask, b.secs);
        check(b.done, "paced save transfer with 5% loss completes, package byte-identical");
        check(b.served <= b.n + b.n / 4, "paced save transfer with 5% loss serves at most 1.25x the package's chunks");
        check(b.reask > 0, "lost chunks are asked again");
        proto::SaveXfer px(d.wstring() + L"\\", [](const std::string&) {});
        px.pace(0, 0);
        check(px.win() == 1 && px.retry() == 0.1, "pace clamps a window under 1 to 1 and a retry under 0.1 s to 0.1 s");
        px.pace(1000, 99);
        check(px.win() == proto::SX_WIN && px.retry() == 10, "pace clamps the window to SX_WIN and the retry to 10 s");
    }
    fs::remove_all(d, ec);
    std::printf("%s (%d failed)\n", fails ? "FAIL" : "ALL PASS", fails);
    return fails ? 1 : 0;
}
