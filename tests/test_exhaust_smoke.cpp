// The smoke from a mod car's exhaust ends: its section of the car file, how much an engine smokes and the puffs. No disc.

#include "test_framework.h"

#include "gt4r/formats/db/mod_cars.h"
#include "gt4r/race/exhaust_smoke.h"

#include <cmath>
#include <string>
#include <vector>

using namespace gt4r;

namespace {
const std::string kBase = "[car]\nlabel = a\nname = A\ndonor = b\n";
bool near(float a, float b) { return std::fabs(a - b) < 1e-3f; }
} // namespace

TEST(exhaust_smoke_section) {
    std::string error;
    std::vector<std::string> warnings;
    const auto none = db::parse_mod_car(kBase, &error, &warnings);
    CHECK(none && !none->exhaust_smoke && warnings.empty());
    const auto on = db::parse_mod_car(kBase + "[exhaust_smoke]\ncolor = black\n", &error, &warnings);
    CHECK(on && on->exhaust_smoke && warnings.empty());
    const auto all = db::parse_mod_car(kBase + "[exhaust_smoke]\ncolor = #FF8000\namount = 2\nidle = 0.3\nsize = 1.5\n", &error, &warnings);
    CHECK(all && all->exhaust_smoke && warnings.empty());
    if (all && all->exhaust_smoke) {
        const auto& s = *all->exhaust_smoke;
        CHECK(near(s.color[0], 1) && near(s.color[1], 128 / 255.0f) && near(s.color[2], 0) && s.amount == 2 && near(s.idle, 0.3f) && s.size == 1.5f);
    }
    const auto numbers = db::parse_mod_car(kBase + "[exhaust_smoke]\ncolor = 0.1 0.2 0.3\n", &error, &warnings);
    CHECK(numbers && numbers->exhaust_smoke && near(numbers->exhaust_smoke->color[1], 0.2f) && warnings.empty());
    // Out of range: held to it. What cannot be read: a warning, the default kept, the car still there.
    const auto far = db::parse_mod_car(kBase + "[exhaust_smoke]\namount = 900\nidle = -3\nsize = 0\n", &error, &warnings);
    CHECK(far && far->exhaust_smoke && far->exhaust_smoke->amount == 4 && far->exhaust_smoke->idle == 0 && near(far->exhaust_smoke->size, 0.25f));
    warnings.clear();
    const auto bad = db::parse_mod_car(kBase + "[exhaust_smoke]\ncolor = soot\namount = lots\nsparkle = 1\n", &error, &warnings);
    CHECK(bad && bad->exhaust_smoke && bad->exhaust_smoke->amount == 1 && warnings.size() == 3);
}

TEST(exhaust_smoke_follows_the_engine) {
    db::ModCarDef::ExhaustSmokeSpec spec;
    spec.idle = 0.1f;
    race::ExhaustSmokeLoad load;
    float idle = 0;
    for (int i = 0; i < 60; ++i) idle = load.step(spec, 0, 0.1f, 1 / 60.0f);
    CHECK(near(idle, 0.1f));
    const float pressed = load.step(spec, 1, 0.2f, 1 / 60.0f);
    float held = 0;
    for (int i = 0; i < 300; ++i) held = load.step(spec, 1, 0.2f, 1 / 60.0f);
    float high = 0;
    for (int i = 0; i < 300; ++i) high = load.step(spec, 1, 1, 1 / 60.0f);
    CHECK(pressed > held && held > high && high > idle && pressed <= 1);
    CHECK(near(load.step(spec, 0, 1, 1 / 60.0f), 0.1f));
}

TEST(exhaust_smoke_puffs) {
    race::ExhaustSmoke smoke;
    db::ModCarDef::ExhaustSmokeSpec spec;
    const std::vector<race::ExhaustEnd> ends{{{1, 0.2f, 0}, {1, 0, 0}}, {{-1, 0.2f, 0}, {-1, 0, 0}}};
    const auto run = [&](float speed, float throttle, int steps) {
        for (int i = 0; i < steps; ++i) {
            smoke.emit(0, spec, ends, gt3r::render::Mat4::identity(), {0, 0, -speed}, throttle, 0.5f, 1, 1 / 60.0f);
            smoke.update(1 / 60.0f);
        }
    };
    run(0, 1, 60);
    const size_t standing = smoke.live();
    CHECK(standing > 20);
    bool left = false, right = false;
    for (const auto& p : smoke.puffs())
        if (p.live) {
            left = left || p.pos.x < -1, right = right || p.pos.x > 1;
            CHECK(std::isfinite(p.pos.x) && p.size > 0 && p.size < 6 && p.alpha <= 0.9f);
        }
    CHECK(left && right);
    // Never more than the pool; a state put back goes on the same; gone after its life.
    const race::ExhaustSmoke::State kept = smoke.state();
    run(90, 1, 600);
    CHECK(smoke.live() > standing && smoke.live() <= race::ExhaustSmoke::kPuffs);
    smoke.set_state(kept);
    CHECK(smoke.live() == standing);
    for (int i = 0; i < 180; ++i) smoke.update(1 / 60.0f);
    CHECK(smoke.live() == 0);
    // Asked for none, or no ends to come from: none.
    smoke.clear();
    spec.amount = 0;
    run(0, 1, 60);
    spec.amount = 1;
    smoke.emit(0, spec, {}, gt3r::render::Mat4::identity(), {0, 0, 0}, 1, 0.5f, 1, 1 / 60.0f);
    CHECK(smoke.live() == 0);
}
