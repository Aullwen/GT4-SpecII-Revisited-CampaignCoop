#pragma once

// The co-op campaign's side of the game's own menus (docs/specs/campaign_coop.md): the events of Gran Turismo mode a lobby can
// race, whether a car may enter one (the event page's own check, the scripts' getViolatedRegulation), and a player's gains
// put into its own saved game.

#include "gt4r/formats/db/race_events.h"
#include "gt4r/menu/save_editor.h"
#include "gt4r/net/campaign.h"
#include "gt4r/net/car_choice.h"

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gt4r::menu {

class CampaignEvents {
public:
    struct Race {
        std::string label, name; // the RACE label ("am_sunday_0001"), its course's name
        db::RaceEvent event;
    };
    struct Event {
        std::string name; // "Sunday Cup", with its level
        std::vector<Race> races;
    };
    struct Hall {
        std::string title;
        std::vector<Event> events;
    };
    // `editor`: started on a new game. `course_here`: whether the lobby has a course.
    CampaignEvents(std::unique_ptr<SaveEditor> editor, const std::function<bool(const std::string& course)>& course_here);
    ~CampaignEvents();

    // The single events, whose race the lobby can run: a field of the event's own, a number of laps. (A championship is a
    // series with points of its own; a race against the clock has no laps.)
    const std::vector<Hall>& halls() const { return halls_; }
    const Race* find(const std::string& label) const;
    // The event's prizes by place, in credits.
    static std::array<s64, 6> prizes(const db::RaceEvent& e);
    // What the event asks of a car, in words: "FF, 1000 kg or less" ("": nothing), and the license it asks for ("": none).
    static std::string rules_text(const db::RaceEvent& e);
    static std::string license_text(const db::RaceEvent& e);

    // Why a garage car, as it is sent, may not enter ("" : it may).
    std::string problem(const net::CarChoice& c, const std::string& label);

private:
    std::unique_ptr<SaveEditor> editor_;
    std::vector<Hall> halls_;
};

// Whether the player of a saved game holds the license an event asks for.
bool campaign_license_held(Runtime& rt, const db::RaceEvent& e);

// What a player's own race leaves in its garage car.
struct CampaignRun {
    int garage_slot = -1;
    float distance_m = 0;
    u32 time_ms = 0; // the whole race's (0: not finished)
    std::optional<std::array<u8, 0x20>> condition; // the car's, as the race left it
};
// A race's gains into the saved game of `rt`: the credits, the event's record (won when the team won), the totals, the diary's
// day, the car's distance and condition; then saved, as the game saves by itself. Returns the credits.
s64 apply_campaign_gain(Runtime& rt, const std::string& label, const net::CampaignGain& gain, const CampaignRun& run);

} // namespace gt4r::menu
