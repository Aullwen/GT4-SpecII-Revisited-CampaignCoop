// The co-op campaign's rules (docs/specs/campaign_coop.md): the teams' points, who is classified, what a player gets, and the
// event and the result in the host's record.

#include "test_framework.h"

#include "gt4r/net/campaign.h"
#include "gt4r/net/lobby.h"
#include "gt4r/net/spectate.h"

#include "net_ports.h"

#include <algorithm>
#include <bit>
#include <functional>
#include <chrono>
#include <thread>

using namespace gt4r;
using net::Team;

namespace {

// `cars` on the road, the blue ones at `places` (from 1).
std::vector<net::TeamCar> field(int cars, std::initializer_list<int> places) {
    std::vector<net::TeamCar> order(size_t(cars), net::TeamCar{Team::Red, true});
    for (int p : places) order[size_t(p - 1)].team = Team::Blue;
    return order;
}

constexpr u8 kCpu = gt3r::net::kCpuId;
const std::array<s64, 6> kPrizes{5000, 2500, 1500, 1000, 500, 300};

} // namespace

TEST(net_campaign_team_score) {
    // Two against six, the blues third and fifth.
    const net::TeamScore a = net::team_score(field(8, {3, 5}));
    CHECK(a.blue == 700 && a.red == 550 && a.winner == Team::Blue);
    CHECK((a.cars == std::vector<int>{250, 200, 400, 100, 300, 0, 0, 0}));
    // Three against six, the players second, fifth and eighth.
    const net::TeamScore b = net::team_score(field(9, {2, 5, 8}));
    CHECK(b.blue == 900 && b.red == 950 && b.winner == Team::Red);
    // Teammates behind count for nothing; the first's 50 go to its team.
    const net::TeamScore c = net::team_score(field(3, {1, 2, 3}));
    CHECK(c.blue == 50 && c.red == 0);
    // Every order of every size: all the pairs shared out, one first, never a draw.
    for (int blue = 1; blue <= 4; ++blue)
        for (u32 mask = 0; mask < 1u << 10; ++mask) {
            if (std::popcount(mask) != blue) continue;
            std::vector<net::TeamCar> order(10);
            for (int i = 0; i < 10; ++i) order[size_t(i)].team = (mask >> i) & 1 ? Team::Blue : Team::Red;
            const net::TeamScore s = net::team_score(order);
            CHECK(s.blue + s.red == 100 * blue * (10 - blue) + 50 && s.blue != s.red);
        }
}

TEST(net_campaign_not_classified) {
    // A blue car that left: no points, behind every car that finished.
    std::vector<net::TeamCar> order = field(4, {1, 4});
    order[3].classified = false;
    net::TeamScore s = net::team_score(order);
    CHECK(s.blue == 250 && s.red == 200 && s.cars[3] == 0);
    // Where it stands in the list changes nothing.
    std::rotate(order.begin(), order.begin() + 3, order.end());
    s = net::team_score(order);
    CHECK(s.blue == 250 && s.red == 200);
    // Nobody finished: nobody won.
    for (net::TeamCar& c : order) c.classified = false;
    s = net::team_score(order);
    CHECK(s.blue == 0 && s.red == 0 && !s.winner);
}

TEST(net_campaign_classification) {
    // By time, not by the order they are given in; then the computer's cars still on the road by place; then a player still
    // racing and the cars that left.
    const std::vector<net::CampaignFinisher> order = net::classify({
        {0, false, true, false, 9000, 3}, {1, false, false, false, -1, 4}, {2, false, false, true, -1, 6},
        {kCpu, true, true, false, 8000, 2}, {u8(kCpu + 1), true, false, false, -1, 5}, {u8(kCpu + 2), true, false, false, -1, 1},
    });
    CHECK((order == std::vector<net::CampaignFinisher>{{kCpu, true, true}, {0, false, true}, {u8(kCpu + 2), true, true}, {u8(kCpu + 1), true, true}, {1, false, false}, {2, false, false}}));
}

TEST(net_campaign_gains) {
    net::CampaignResult r;
    r.round = 1;
    // Won, 700 to 550: the first prize to both players, wherever they came, the event won.
    for (int i = 0; i < 8; ++i) r.order.push_back(i == 2 ? net::CampaignFinisher{0, false, true} : i == 4 ? net::CampaignFinisher{1, false, true} : net::CampaignFinisher{u8(kCpu + i), true, true});
    for (u8 id : {u8(0), u8(1)}) {
        const std::optional<net::CampaignGain> g = net::campaign_gain(r, id, kPrizes);
        CHECK(g && g->won && g->classified && g->credits == 5000 && g->record_place == 0 && g->score.blue == 700);
    }
    CHECK(net::campaign_gain(r, 0, kPrizes)->place == 2 && net::campaign_gain(r, 0, kPrizes)->points == 400);
    // One of a team that won left the race: nothing for it.
    r.order.push_back({2, false, false});
    CHECK(net::campaign_gain(r, 2, kPrizes)->credits == 0 && !net::campaign_gain(r, 2, kPrizes)->won);
    // Not in the race, and a CPU car's id: no gain at all.
    CHECK(!net::campaign_gain(r, 5, kPrizes) && !net::campaign_gain(r, kCpu, kPrizes));
    // Lost: half the place's prize; the first on the road is recorded second, as the team did not win.
    r.order = {{0, false, true}, {kCpu, true, true}, {u8(kCpu + 1), true, true}, {1, false, true}, {2, false, true}};
    r.order.push_back({3, false, true}), r.order.push_back({4, false, true}); // 1st, 4th .. 7th against 2: 250 to 800
    const std::optional<net::CampaignGain> lost = net::campaign_gain(r, 0, kPrizes);
    CHECK(lost && !lost->won && lost->credits == 2500 && lost->record_place == 1 && lost->score.red == 800);
    CHECK(net::campaign_gain(r, 1, kPrizes)->credits == 500 && net::campaign_gain(r, 1, kPrizes)->record_place == 3);
    CHECK(net::campaign_gain(r, 4, kPrizes)->credits == 150); // (seventh: the last prize there is)
}

TEST(net_campaign_record) {
    net::Member m;
    m.account = "Host", m.course = "tsukuba", m.lobby_name = "Sunday crew", m.round = 4;
    m.limits.min_weight = 900;
    const Bytes before = net::encode_member(m, true);
    m.event = "am_sunday_0001";
    m.result.round = 3;
    for (int i = 0; i < 30; ++i) m.result.order.push_back({u8(kCpu + i), true, i != 7});
    m.result.order.push_back({0, false, true}), m.result.order.push_back({1, false, false});
    const Bytes data = net::encode_member(m, true);
    const std::optional<net::Member> back = net::decode_member(data);
    CHECK(back && back->event == m.event && back->result == m.result && back->limits == m.limits && back->lobby_name == m.lobby_name);
    // What an older build reads is the record as it was: the extension comes after all of it.
    CHECK(data.size() > before.size() && std::equal(before.begin(), before.end(), data.begin()));
    // Without a campaign the record is the base game's, byte for byte.
    CHECK(!net::decode_member(before)->result.round && net::decode_member(before)->event.empty());
    // A later build's longer section is read past; a cut one is refused; a guest's record never has one.
    const size_t at = before.size();
    Bytes longer = data;
    longer[at + 1] = u8(longer[at + 1] + 2), longer.push_back(9), longer.push_back(9);
    CHECK(net::decode_member(longer) && net::decode_member(longer)->result == m.result);
    CHECK(!net::decode_member(ByteSpan(data.data(), data.size() - 1)));
    CHECK(net::decode_member(net::encode_member(m, false))->event.empty());
    // The largest record there is still fits the session's block: the chat makes room.
    m.choice.emplace();
    m.choice->label = std::string(40, 'c'), m.choice->garage = true;
    m.choice->package = std::string(64, 'a'), m.choice->donor = std::string(40, 'd'), m.choice->package_size = 1;
    m.lobby_name = std::string(32, 'n'), m.course_digest = std::string(64, 'b'), m.course_package = std::string(64, 'b'), m.course_name = std::string(48, 'x');
    for (u16 i = 1; i <= 3; ++i) m.chat.push_back({i, std::string(net::kChatMaxText, 'h')});
    const Bytes big = net::encode_member(m, true);
    CHECK(big.size() <= 1024);
    CHECK(net::decode_member(big) && net::decode_member(big)->result == m.result && net::decode_member(big)->event == m.event);
}

// Two lobbies on the loopback: the event reaches the guest with its rules on the players' cars, the race carries it, and after
// the race the host's result reaches the guest.
TEST(net_campaign_lobby) {
    struct Machine {
        gt3r::net::Session session;
        net::Lobby lobby{session};
        Machine() { session.set_disc({"gt4", "another game"}); }
    } a, b;
    gt3r::net::Session::set_advertise_lan(false);
    const auto until = [&](const std::function<bool()>& done) {
        for (int t = 0; t < 8000; t += 2) {
            a.lobby.poll(), b.lobby.poll();
            if (done()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        return false;
    };
    for (net::Lobby* l : {&a.lobby, &b.lobby}) {
        l->check_car = [](const net::CarChoice& c, const net::LobbyLimits&) { return std::string(c.garage && c.label.rfind("cpu", 0) == 0 ? "a setting out of its range" : ""); };
        l->check_entry = [](const net::CarChoice& c, const std::string& event) { return std::string(event == "am_ff_0001" && c.label != "civic" ? "the event is for FF cars" : ""); };
        l->check_opponent = [](const net::CarChoice& c) { return std::string(c.digest ? "" : "the car is different on this disc"); };
        l->build_car = [](const net::CarChoice&, const std::string&) { return std::optional<sim::Equipment>(sim::Equipment{}); };
    }
    std::string error;
    CHECK(test::on_free_port([&](u16 port) { return a.session.host(port, "One", "", 0, &error); }));
    a.lobby.begin("One");
    CHECK(b.session.join("127.0.0.1:" + std::to_string(a.session.port()), "Two", "", 0, &error));
    b.lobby.begin("Two");
    CHECK(until([&] { return b.lobby.active() && a.lobby.count() == 2 && a.lobby.heard(1) && b.lobby.heard(0); }));
    a.lobby.enter_sync(), b.lobby.enter_sync();
    net::CarChoice cpu;
    cpu.label = "cpu_civic", cpu.garage = true, cpu.digest = 5;
    a.lobby.set_cpu_cars({cpu, cpu});
    const auto announce = [](net::Lobby& l, const char* car, const char* event) {
        l.change([&](net::Member& m) {
            m.choice.emplace(), m.choice->label = car, m.choice->garage = true, m.choice->digest = 1, m.sequence = 8;
            if (event) m.event = event, m.course = "tsukuba";
        });
    };
    announce(a.lobby, "civic", ""), announce(b.lobby, "supra", nullptr);
    // No event: the entry rules are not asked, and a CPU car is held to the garage's settings as ever.
    CHECK(until([&] { return a.lobby.member(1).choice && b.lobby.host_member().choice && b.lobby.remote_cpu_cars().size() == 2 && !b.lobby.remote_cpu_cars()[1].label.empty(); }));
    CHECK(a.lobby.car_problem(1).empty() && !b.lobby.remote_cpu_problem().empty());
    // The event: the guest's car may not enter, on both machines; the event's field may.
    announce(a.lobby, "civic", "am_ff_0001");
    CHECK(until([&] { return b.lobby.host_member().event == "am_ff_0001"; }));
    CHECK(a.lobby.car_problem(1) == "the event is for FF cars" && b.lobby.car_problem(1) == a.lobby.car_problem(1) && a.lobby.car_problem(0).empty());
    CHECK(b.lobby.remote_cpu_problem().empty());
    CHECK(a.lobby.waiting_for() == "Two: the event is for FF cars");
    announce(b.lobby, "civic", nullptr);
    a.lobby.want_race("tsukuba");
    std::optional<net::OnlineRace> ra, rb;
    CHECK(until([&] {
        if (!ra) ra = a.lobby.take_race();
        if (!rb) rb = b.lobby.take_race();
        return ra && rb;
    }));
    if (!ra || !rb) return;
    CHECK(rb->event == "am_ff_0001" && rb->cars.size() == 4 && rb->round == ra->round);
    // Back from it: the host's result, of the race both had.
    net::CampaignResult r{ra->round, {{1, false, true}, {kCpu, true, true}, {0, false, true}, {u8(kCpu + 1), true, true}}};
    a.lobby.change([&](net::Member& m) { m.result = r; });
    a.lobby.end_race(), b.lobby.end_race();
    CHECK(until([&] { return b.lobby.host_member().result.round == rb->round; }));
    CHECK(b.lobby.host_member().result == r);
    const std::optional<net::CampaignGain> g = net::campaign_gain(b.lobby.host_member().result, u8(b.session.my_id()), kPrizes);
    CHECK(g && g->won && g->score.blue == 350 && g->score.red == 100);
}
