#pragma once

// The co-op campaign (docs/specs/campaign_coop.md): the players of a lobby race an event of Gran Turismo mode as one team (blue)
// against the computer's cars (red). This is the part that knows no disc, no session and no save: who is classified, the
// teams' points, what each player gets.

#include "gt4r/base/types.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace gt4r::net {

enum class Team : u8 { Blue, Red }; // the players', the computer's

constexpr int kPointsPerCar = 100; // for each car of the other team classified behind
constexpr int kPointsFirst = 50;   // to the car that finishes first, beside them

// A car in finishing order. One that is not classified (it left, or a player's that did not finish) gets no points and
// counts as behind every classified car.
struct TeamCar {
    Team team = Team::Red;
    bool classified = true;
};
struct TeamScore {
    std::vector<int> cars; // each car's points, in the order given
    int blue = 0, red = 0;
    std::optional<Team> winner; // none: no car was classified
};
// `order`: the race's order; the cars not classified may stand anywhere in it.
TeamScore team_score(const std::vector<TeamCar>& order);

// A race's cars as its host sees them when it ends, in any order.
struct CampaignCar {
    u8 id = 0;             // gt3r::net::Player::id
    bool cpu = false;
    bool finished = false, retired = false;
    s64 time_units = -1;   // finished: its time
    int place = 0;         // its place on the road (1 the leader)
};
// The classification: the cars that finished by their times, then the computer's still racing by their place on the road (the
// host ended the race under them), then the rest, not classified.
struct CampaignFinisher {
    u8 id = 0;
    bool cpu = false, classified = false;
    bool operator==(const CampaignFinisher&) const = default;
};
std::vector<CampaignFinisher> classify(std::vector<CampaignCar> cars);
TeamScore team_score(const std::vector<CampaignFinisher>& order);

// The result of a race, the host's word (its record carries it to every player).
struct CampaignResult {
    u16 round = 0; // the lobby's round it was (OnlineRace::round); 0: none
    std::vector<CampaignFinisher> order;
    bool operator==(const CampaignResult&) const = default;
};

// What a player gets. `prizes`: the event's by place, in credits. The team won: every player classified gets the first
// place's prize and the event counts as won. It lost: half of the prize of the player's own place, the race counted at
// that place, never as the first. Not classified: nothing.
struct CampaignGain {
    bool classified = false, won = false;
    int place = 0;        // among all the cars, 0 the first
    int record_place = 0; // what the player's record keeps
    s64 credits = 0;
    int points = 0;       // the player's own
    TeamScore score;
};
// None: the player is not in the result.
std::optional<CampaignGain> campaign_gain(const CampaignResult& result, u8 player, const std::array<s64, 6>& prizes);

} // namespace gt4r::net
