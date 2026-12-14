#include "s2m_lshold_logic.h"
#include "s2m_csave_logic.h"
#include "s2m_dlgview.h"
#include <string>
#include "s2m_solo_logic.h"
#include "s2m_wpkg.h"

#include <cstdio>

static int fails = 0;
static void check(bool ok, const char* what)
{
    if (!ok)
    {
        ++fails;
        std::printf("FAIL %s\n", what);
    }
}

static lsh::Gate ok()
{
    lsh::Gate g;
    g.flag = 1; g.sxjoin = 1; g.wpkg = 1;
    g.client = true; g.relay = true; g.joined = false; g.loadDelegate = true; g.loadBegan = true;
    g.code = 0; g.rawNum = 5000000; g.rawHead = 0xBB;
    return g;
}

int main()
{
    using lsh::Why;
    check(lsh::decide(ok()) == Why::hold, "joining client, load delegate, good raw: hold");
    { auto g = ok(); g.flag = 0; check(lsh::decide(g) == Why::off, "lshold=0: stock"); }
    { auto g = ok(); g.sxjoin = 0; check(lsh::decide(g) == Why::off, "sxjoin=0: stock"); }
    { auto g = ok(); g.wpkg = 0; check(lsh::decide(g) == Why::off, "wpkg=0: stock"); }
    { auto g = ok(); g.client = false; check(lsh::decide(g) == Why::host, "host: stock"); }
    { auto g = ok(); g.relay = false; check(lsh::decide(g) == Why::norelay, "no relay (solo): stock"); }
    { auto g = ok(); g.joined = true; check(lsh::decide(g) == Why::joined, "already in the host session: later loads stock"); }
    { auto g = ok(); g.loadDelegate = false; check(lsh::decide(g) == Why::notload, "other delegate: stock"); }
    { auto g = ok(); g.loadBegan = false; check(lsh::decide(g) == Why::nobegin, "menu save read with no world load begun: stock"); }
    { auto g = ok(); g.loadBegan = false; g.loadDelegate = false; check(lsh::decide(g) == Why::notload, "other delegate wins over nobegin"); }
    { auto g = ok(); g.loadBegan = false; g.relay = false; check(lsh::decide(g) == Why::nobegin, "main-menu save read without a relay: nobegin, not logged as norelay"); }
    { auto g = ok(); g.loadDelegate = false; g.relay = false; g.joined = true; check(lsh::decide(g) == Why::notload, "other delegate with no relay: notload"); }
    { auto g = ok(); g.code = 6; check(lsh::decide(g) == Why::badbuf, "read error code: stock"); }
    { auto g = ok(); g.rawNum = 100; check(lsh::decide(g) == Why::badbuf, "tiny raw: stock"); }
    { auto g = ok(); g.rawHead = 0xBA; check(lsh::decide(g) == Why::badbuf, "raw without save version: stock"); }
    { auto g = ok(); g.rawHead = 0xBE; check(lsh::decide(g) == Why::hold && lsh::strip_wanted(g, 1), "game 26123434 save version be: held like bb"); }
    { s2m_savefile::g_acceptU21 = false; auto g = ok(); g.rawHead = 0xBE; check(lsh::decide(g) == Why::badbuf, "savebe=0: version be is stock again"); s2m_savefile::g_acceptU21 = true; }

    check(lsh::strip_wanted(ok(), 1), "PL1 joining client world load: co-op bodies stripped");
    { auto g = ok(); g.client = false; check(lsh::strip_wanted(g, 1), "PL1 host world load: stripped"); }
    { auto g = ok(); g.client = false; g.relay = false; check(lsh::strip_wanted(g, 1), "PL1 solo world load: stripped"); }
    { auto g = ok(); g.joined = true; check(lsh::strip_wanted(g, 1), "PL1 client reload inside the session: stripped"); }
    { auto g = ok(); g.flag = 0; g.sxjoin = 0; g.wpkg = 0; check(lsh::strip_wanted(g, 1), "PL1 strip does not depend on the hold flags"); }
    check(!lsh::strip_wanted(ok(), 0), "PL1 ldstrip=0: save loads unchanged");
    { auto g = ok(); g.loadBegan = false; check(!lsh::strip_wanted(g, 1), "PL1 main-menu save read: not stripped"); }
    { auto g = ok(); g.loadDelegate = false; check(!lsh::strip_wanted(g, 1), "PL1 other delegate: not stripped"); }
    { auto g = ok(); g.code = 6; check(!lsh::strip_wanted(g, 1), "PL1 read error: not stripped"); }
    { auto g = ok(); g.rawNum = 100; check(!lsh::strip_wanted(g, 1), "PL1 tiny raw: not stripped"); }
    { auto g = ok(); g.rawHead = 0xBA; check(!lsh::strip_wanted(g, 1), "PL1 not a save: not stripped"); }
    check(lsh::step(10, 0, 120, 9, 20) == lsh::Step::wait, "in time, host sending: wait");
    check(lsh::step(121, 0, 120, 120, 20) == lsh::Step::timeout, "past lsholdwait: timeout");
    check(lsh::step(30, 0, 120, 5, 20) == lsh::Step::silent, "host silent 25 s: release");

    lsh::Ap a = lsh::parse_ap("#S2CA 1 abc123\nW\tabc123\n3\tq_a\n2\tq_b\n");
    check(a.stamped && a.cid && *a.cid == "abc123" && a.w && *a.w == "abc123" && a.n == 5, "stamped record with campaign");
    check(!lsh::is_other(a, "abc123", 1), "same campaign: not other");
    check(lsh::is_other(a, "zzz", 1), "other campaign: other");
    lsh::Ap b = lsh::parse_ap("#S2CA 1\n4\tq_a\n");
    check(b.stamped && !b.cid && b.n == 4 && lsh::is_other(b, "abc123", 0), "record without campaign and events: other");
    lsh::Ap c = lsh::parse_ap("#S2CA 1\r\n");
    check(!c.stamped && c.n == 0, "CR head is not the stamp");
    lsh::Ap d = lsh::parse_ap("");
    check(!d.cid && d.n == 0 && !lsh::is_other(d, "abc123", 0) && lsh::is_other(d, "abc123", 1), "no record: other only with cswc");
    lsh::Ap e = lsh::parse_ap("#S2CA 1 abc123\n7\tq_a\n");
    check(lsh::is_other(e, "abc123", 1) && !lsh::is_other(e, "abc123", 0), "no W line: other only with cswc (as n7boot)");
    std::string wid = s2m_wpkg::world_id(lsh::epoch_ms());
    std::printf("     world request id now: %s\n", wid.c_str());
    check(wid.size() == 14 && s2m_wpkg::is_world_id(wid), "epoch-ms request id is a world request id (14 chars, '9' + 13 digits)");
    check(!s2m_wpkg::is_world_id(s2m_wpkg::world_id(13436890393406LL)), "the 15-char id of the live run (uptime-based wall_ms) is not a world id");
    check(s2m_wpkg::is_world_id(s2m_wpkg::world_id(1792398000000LL)), "2026 epoch ms gives a world id");

    using namespace solo;
    check(eff_mask(0x60f, polStock, false) == 0x60f, "solo game: stock mask");
    check(eff_mask(0x60f, polHost, false) == 0x60d, "co-op host: Auto masked");
    check(eff_mask(0x60f, polHost, true) == 0x60f, "co-op host, join autosave pass: Auto through");
    check(eff_mask(0x60d, polStock, true) == 0x60f, "join pass also beats a stock mask without Auto (HostNoAutoTypeSave pak)");
    check(eff_mask(0x60d, polStock, false) == 0x60d, "no pass: stock mask kept");
    check(eff_mask(0x60f, polClient, false) == 0x402, "client: Auto only");
    PassCount pc;
    count_pass(pc, false, kAutoType, true);
    count_pass(pc, true, 2, true);
    check(pc.asked == 0 && pc.allowed == 0, "only Auto asks inside the pass window count");
    count_pass(pc, true, kAutoType, false);
    count_pass(pc, true, kAutoType, true);
    check(pc.asked == 2 && pc.allowed == 1, "pass window counts CanSaveNow(Auto) asked/allowed");
    // Player-started loads in the host's session (NOLA issues #123 and #96: F8 loaded an old character).
    {
        auto g = ok(); g.joined = true;
        check(lsh::self_load(g, false), "self load: joined client, world load the mod did not ask for");
        check(!lsh::self_load(g, true), "self load: the mod asked for this load (follows the host)");
        auto h = g; h.joined = false; check(!lsh::self_load(h, false), "self load: not yet in the host's session (joining load)");
        h = g; h.client = false; check(!lsh::self_load(h, false), "self load: host never counts");
        h = g; h.relay = false; check(!lsh::self_load(h, false), "self load: solo game (no relay)");
        h = g; h.loadDelegate = false; check(!lsh::self_load(h, false), "self load: other delegate is not a world load");
        h = g; h.loadBegan = false; check(!lsh::self_load(h, false), "self load: main-menu save read is not a world load");
    }
    {
        using csx::GuardAct;
        csx::Guard g;
        g.on = true; g.have = true; g.snapPawn = 0x1000; g.pawn = 0x2000; g.snapSess = 3; g.sess = 3; g.snapSelf = 0; g.self = 1; g.age = 30; g.maxAge = 900;
        check(csx::guard_decide(g) == GuardAct::restore, "guard: player load after the snapshot, new pawn, same session -> restore");
        auto h = g; h.on = false; check(csx::guard_decide(h) == GuardAct::off, "guard: n7guard=0");
        h = g; h.have = false; check(csx::guard_decide(h) == GuardAct::nosnap, "guard: no snapshot yet (first load of the session)");
        h = g; h.pawn = h.snapPawn; check(csx::guard_decide(h) == GuardAct::samepawn, "guard: same pawn, nothing was loaded");
        h = g; h.pawn = 0; check(csx::guard_decide(h) == GuardAct::samepawn, "guard: no pawn");
        h = g; h.sess = 4; check(csx::guard_decide(h) == GuardAct::othersess, "guard: snapshot from another co-op session");
        h = g; h.sess = -1; h.snapSess = -1; check(csx::guard_decide(h) == GuardAct::othersess, "guard: session unknown");
        h = g; h.self = 0; check(csx::guard_decide(h) == GuardAct::noself, "guard: the mod's own load (host followed) keeps its own rules");
        h = g; h.snapSelf = 2; h.self = 2; check(csx::guard_decide(h) == GuardAct::noself, "guard: snapshot taken after the last player load");
        h = g; h.age = 901; check(csx::guard_decide(h) == GuardAct::stale, "guard: snapshot older than n7guardmax");
        h = g; h.age = -1; check(csx::guard_decide(h) == GuardAct::stale, "guard: clock went back");
        check(std::string(csx::guard_name(GuardAct::noself)) == "no player load", "guard: names");
    }
    // Joiner stuck in a host-only mission dialog (NOLA issue #115, Yanov / E12_MQ01).
    {
        const std::set<std::string> ms = {"e12_mq01", "ancq01_p", "e05_sq02"};
        std::string w;
        check(s2m_dlgview::mission_of("e12_mq01_dialog_yanovstart_prypat_65211", ms) == "e12_mq01", "mission of a quest answer");
        check(s2m_dlgview::mission_of("ancq01_p_dialog_x_1", ms) == "ancq01_p", "mission id with an underscore");
        check(s2m_dlgview::mission_of("e12_mq011_dialog_x", ms).empty(), "no partial id match (e12_mq011 is not e12_mq01)");
        check(s2m_dlgview::mission_of("e12", ms).empty() && s2m_dlgview::mission_of("_e12_mq01_x", ms).empty(), "no id: no mission");
        check(s2m_dlgview::host_only({"e12_mq01_dialog_yanovstart_prypat_65211", "e12_mq01_dialog_yanovstart_prypat_65212", "e12_mq01_dialog_yanovstart_prypat_65213"}, ms, w) && w == "e12_mq01",
              "three answers of the host-only mission: the joiner hands the dialog back");
        check(!s2m_dlgview::host_only({"e12_mq01_dialog_yanovstart_prypat_65211", "trader_trade_1"}, ms, w) && w.empty(), "a trade/goodbye answer leaves the dialog usable");
        check(!s2m_dlgview::host_only({}, ms, w), "no answers on screen yet: undecided");
        check(!s2m_dlgview::host_only({"e12_mq01_dialog_x"}, {}, w), "qmuteq=0: nothing is host-only");
        check(!s2m_dlgview::host_only({"e07_mq02_dialog_x"}, ms, w), "a mission that also runs on the joiner");
    }
    std::printf("%s %d fail(s)\n", fails ? "FAIL" : "PASS", fails);
    return fails ? 1 : 0;
}
