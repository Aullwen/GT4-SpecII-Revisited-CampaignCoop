#include "gt4r/menu/campaign.h"

#include "gt4r/menu/game.h"
#include "gt4r/menu/game_internal.h"
#include "gt4r/menu/no_card.h"
#include "gt4r/race/race_flow.h"

#include "base/log.h"

#include <algorithm>

namespace gt4r::menu {

using script::Value;

CampaignEvents::CampaignEvents(std::unique_ptr<SaveEditor> editor, const std::function<bool(const std::string&)>& course_here) : editor_(std::move(editor)) {
    db::SpecDb* sdb = editor_->natives().db().db.get();
    if (!sdb) return;
    const db::RaceEvents rows(*sdb, editor_->read_);
    for (const SaveEditor::EventList& list : editor_->events()) {
        Hall hall;
        hall.title = list.title;
        for (const SaveEditor::Event& e : list.events) {
            if (e.championship) continue;
            Event out;
            out.name = e.name + (e.level.empty() ? "" : " (" + e.level + ")");
            for (const SaveEditor::EventRace& r : e.races) {
                std::optional<db::RaceEvent> row = rows.event(r.label);
                if (!row || row->grid < 2 || row->laps < 1 || row->laps > 99 || race::row_time_limit_ms(row->bytes) > 0) continue;
                if (!course_here(row->course) || rows.pool(*row).empty()) continue;
                out.races.push_back({r.label, r.name.empty() ? row->course : r.name, std::move(*row)});
            }
            if (!out.races.empty()) hall.events.push_back(std::move(out));
        }
        if (!hall.events.empty()) halls_.push_back(std::move(hall));
    }
}
CampaignEvents::~CampaignEvents() = default;

const CampaignEvents::Race* CampaignEvents::find(const std::string& label) const {
    for (const Hall& h : halls_)
        for (const Event& e : h.events)
            for (const Race& r : e.races)
                if (r.label == label) return &r;
    return nullptr;
}

std::array<s64, 6> CampaignEvents::prizes(const db::RaceEvent& e) {
    std::array<s64, 6> out{};
    for (size_t i = 0; i < out.size(); ++i) out[i] = s64(e.prize[i]) * 100;
    return out;
}

std::string CampaignEvents::license_text(const db::RaceEvent& e) {
    static const char* const kNames[] = {"", "National B", "National A", "International B", "International A", "Super"};
    return e.need_license ? std::string(e.need_license < 6 ? kNames[e.need_license] : "?") + " license" : std::string();
}

std::string CampaignEvents::rules_text(const db::RaceEvent& e) {
    std::string out;
    const auto add = [&out](const std::string& s) { out += (out.empty() ? "" : ", ") + s; };
    const auto named = [&](u8 v, std::initializer_list<const char*> names) {
        if (v && v <= names.size()) add(names.begin()[v - 1]);
    };
    named(e.need_car_type, {"production cars", "race cars", "convertibles"});
    named(e.need_country, {"Japanese cars", "American cars", "British cars", "Italian cars", "French cars", "German cars", "European cars"});
    named(e.need_drivetrain, {"FR", "FF", "4WD", "MR", "RR"});
    named(e.need_aspiration, {"naturally aspirated", "turbo", "supercharged"});
    named(e.need_tire, {"standard tires", "standard or sports tires", "dirt tires", "snow tires"});
    if (e.need_ps) add(std::to_string(e.need_ps) + " PS or more");
    if (e.limit_weight) add(std::to_string(e.limit_weight * 10) + " kg or less");
    if (e.limit_length) add(std::to_string(e.limit_length * 100) + " mm or less");
    if (e.need_price) add("Cr. " + std::to_string(e.need_price * 10000) + " or more");
    if (e.year_from > 0 && e.year_to > 0) add("from " + std::to_string(e.year_from) + " to " + std::to_string(e.year_to));
    else if (e.year_to > 0) add("up to " + std::to_string(e.year_to));
    else if (e.year_from > 0) add("from " + std::to_string(e.year_from));
    return out;
}

std::string CampaignEvents::problem(const net::CarChoice& c, const std::string& label) {
    const Race* race = find(label);
    if (!race) return "this disc does not have the campaign event";
    if (!c.garage) return "a campaign event is for cars of your garage";
    SaveEditor& ed = *editor_;
    Database& d = ed.natives().db();
    // The car as its owner's garage has it: its record's sheet in use and its condition.
    auto handle = std::make_shared<CarHandle>();
    handle->state = &ed.state(), handle->label = c.label;
    if (!set_car(d, handle->own, c.label, c.paint)) return "this disc has no car " + c.label;
    std::copy(c.equipment.bytes.begin(), c.equipment.bytes.end(), handle->own.active());
    std::copy(c.condition.begin(), c.condition.end(), handle->own.bytes.begin() + 0x498);
    car_figures(d, handle->own, handle->power100, handle->torque100, handle->weight);
    const Value car = make_car_value(ed.natives(), handle);
    // (GT4's scripts spell it "Regulatoin", Spec II's have it right: car_database.cpp)
    Value check = ed.lookup("GTmodeProject::getViolatedRegulatoin");
    if (!check.p || !check.p->callable()) check = ed.lookup("GTmodeProject::getViolatedRegulation");
    if (!check.p || !check.p->callable()) return "the event's rules cannot be read on this disc";
    try {
        const Value result = ed.call(check, {car, Value::string(label)});
        script::Vm& vm = ed.rt_->vm();
        if (!vm.attribute(result, "violated").truthy()) return {};
        const std::string rules = rules_text(race->event);
        if (!vm.attribute(result, "carlist").is_nil()) return "the event does not allow this car";
        return rules.empty() ? "the event does not allow this car" : "the event asks for " + rules;
    } catch (const std::exception& e) {
        LOG_WARN("Campaign: the rules of %s: %s", label.c_str(), e.what());
        return "the event's rules cannot be read on this disc";
    }
}

bool campaign_license_held(Runtime& rt, const db::RaceEvent& e) {
    const std::shared_ptr<GameNatives> n = natives_of(rt);
    return n && event_aspec_allowed(n->db(), rt.game(), e.need_license);
}

s64 apply_campaign_gain(Runtime& rt, const std::string& label, const net::CampaignGain& gain, const CampaignRun& run) {
    const std::shared_ptr<GameNatives> n = natives_of(rt);
    if (!n) return 0;
    GameState& s = rt.game();
    RaceResult r;
    r.kind = RaceResult::Kind::Event, r.race = label;
    r.finished = gain.classified, r.place = gain.record_place;
    r.time_ms = gain.classified && run.time_ms ? run.time_ms : kNoTime;
    r.distance_m = run.distance_m, r.condition = run.condition;
    if (run.garage_slot >= 0 && size_t(run.garage_slot) < s.garage.size() && s.garage[size_t(run.garage_slot)].used) {
        r.garage_slot = run.garage_slot;
        (void)car_from_entry(n->db(), s, run.garage_slot, true); // (a car never driven has no record yet: made here)
    }
    // The game's own result routine, as one race of a sequence of its own: the record, the counts, the diary, the car.
    const auto session = s.race_session;
    s.race_session.best_place = 15;
    const s64 prizes = s.total_prize_money;
    (void)rt.race_finished(r);
    s.race_session = session;
    s.money = std::clamp<s64>(s.money + gain.credits, 0, SaveEditor::kMaxMoney);
    s.total_prize_money = prizes + gain.credits; // (what was paid, not the place's prize)
    s.need_save = true;
    LOG_INFO("Campaign: %s: %s, place %d recorded, %lld credits", label.c_str(), !gain.classified ? "not classified" : gain.won ? "won" : "lost", gain.record_place + 1, (long long)gain.credits);
    autosave(rt);
    return gain.credits;
}

} // namespace gt4r::menu
