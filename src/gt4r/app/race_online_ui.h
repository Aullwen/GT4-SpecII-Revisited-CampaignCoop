#pragma once

// What an online race shows beside the race's own display (docs/specs/net.md "The race's pages"): the players' names over
// their cars, the list of the players, the messages, the pause window (the race goes on under it), what the results wait for.

#include "gt4r/app/app.h"
#include "gt4r/net/campaign.h"
#include "gt4r/net/race_messages.h"

#include <string>
#include <vector>

namespace gt4r {

namespace net {
class NetRace;
}

// The race's cars for a co-op campaign's score (net::classify); `places`: each car's place on the road (1 the leader).
std::vector<net::CampaignCar> campaign_cars(const net::NetRace& net, const std::vector<int>& places);

class OnlineRaceUi {
public:
    // A car's place in the picture: where its name goes (Ui units), how far it is (m); drawn when `seen`.
    struct Label {
        size_t car = 0;
        float x = 0, y = 0, distance = 0;
        bool seen = false;
    };
    // A player's name over a car.
    struct Name {
        std::string player;
        bool shown = true, ghost = false;
    };
    static void draw_names(Ui& ui, const std::vector<Label>& labels, const std::vector<Name>& names);
    // Each frame: the race's messages taken, the old ones gone.
    void frame(net::NetRace& net, double dt);
    // Over the race display. `places`: each car's place (1 the leader), `laps` done.
    void draw_race(Ui& ui, const net::NetRace& net, const std::vector<Label>& labels, const std::vector<int>& places);
    // Before the start: the players the race waits for.
    void draw_waiting(Ui& ui, const net::NetRace& net);
    // A race watched: whose car it is, and the keys.
    void draw_watching(Ui& ui, const net::NetRace& net, size_t car, bool tv);
    void toggle_hints() { hints_ = !hints_; }
    // Under the results: what they wait for, and the keys (`replay`: the race's replay can be watched).
    // (`places`: as draw_race's, for a campaign's score)
    void draw_results_hint(Ui& ui, const net::NetRace& net, bool host, bool replay, const std::vector<int>& places);
    // A race left before its end: the others' list, until the host goes back.
    void draw_left(Ui& ui, const net::NetRace& net, bool host, bool replay, const std::vector<int>& places);

private:
    net::RaceMessages messages_;
    bool hints_ = true;
};

} // namespace gt4r
