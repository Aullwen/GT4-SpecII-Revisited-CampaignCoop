#include "gt4r/net/campaign.h"

#include <algorithm>

namespace gt4r::net {

TeamScore team_score(const std::vector<TeamCar>& order) {
    TeamScore s;
    s.cars.assign(order.size(), 0);
    // The other team's cars behind a car: those classified after it and all those not classified.
    std::array<int, 2> behind{};
    for (const TeamCar& c : order)
        if (!c.classified) ++behind[size_t(c.team)];
    std::optional<size_t> first;
    for (size_t i = order.size(); i-- > 0;) {
        const TeamCar& c = order[i];
        if (!c.classified) continue;
        s.cars[i] = kPointsPerCar * behind[size_t(c.team == Team::Blue ? Team::Red : Team::Blue)];
        ++behind[size_t(c.team)], first = i;
    }
    if (first) s.cars[*first] += kPointsFirst;
    for (size_t i = 0; i < order.size(); ++i) (order[i].team == Team::Blue ? s.blue : s.red) += s.cars[i];
    // (Never equal: only one car has the first's points, and the rest are hundreds.)
    if (first) s.winner = s.blue > s.red ? Team::Blue : Team::Red;
    return s;
}

std::vector<CampaignFinisher> classify(std::vector<CampaignCar> cars) {
    const auto group = [](const CampaignCar& c) { return c.finished ? 0 : c.cpu && !c.retired ? 1 : 2; };
    std::stable_sort(cars.begin(), cars.end(), [&](const CampaignCar& a, const CampaignCar& b) {
        if (group(a) != group(b)) return group(a) < group(b);
        if (a.finished && a.time_units != b.time_units) return a.time_units < b.time_units;
        return a.place < b.place;
    });
    std::vector<CampaignFinisher> out;
    for (const CampaignCar& c : cars) out.push_back({c.id, c.cpu, group(c) < 2});
    return out;
}

TeamScore team_score(const std::vector<CampaignFinisher>& order) {
    std::vector<TeamCar> cars;
    for (const CampaignFinisher& f : order) cars.push_back({f.cpu ? Team::Red : Team::Blue, f.classified});
    return team_score(cars);
}

std::optional<CampaignGain> campaign_gain(const CampaignResult& result, u8 player, const std::array<s64, 6>& prizes) {
    for (size_t i = 0; i < result.order.size(); ++i) {
        const CampaignFinisher& f = result.order[i];
        if (f.cpu || f.id != player) continue;
        CampaignGain g;
        g.score = team_score(result.order);
        g.classified = f.classified, g.won = f.classified && g.score.winner == Team::Blue;
        g.place = int(i), g.points = g.score.cars[i];
        g.record_place = g.won ? 0 : std::max(1, g.place);
        if (g.won) g.credits = prizes[0];
        else if (g.classified) g.credits = prizes[size_t(std::min<int>(g.place, 5))] / 2;
        return g;
    }
    return std::nullopt;
}

} // namespace gt4r::net
