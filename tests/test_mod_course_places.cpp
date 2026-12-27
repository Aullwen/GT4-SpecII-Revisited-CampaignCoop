// Mod courses beyond the Quick race: on the disc's course pages (menu::add_mod_courses_to_lists), with their own pictures or
// made ones (menu/course_art.h), and in an online lobby, whose players must all have the same one (net/mod_course_id.h).

#include "test_framework.h"

#include "menu_run_flow.h"
#include "net_ports.h"

#include "gt4r/formats/course/course_recipe.h"
#include "gt4r/formats/db/specdb.h"
#include "gt4r/menu/course_art.h"
#include "gt4r/net/lobby.h"
#include "gt4r/net/mod_course_id.h"

#include "base/file.h"
#include "formats/png_writer.h"
#include "vfs/vfs.h"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <map>
#include <thread>

using namespace gt4r;
using gt3r::net::Session;

namespace {

namespace fs = std::filesystem;

void write(const fs::path& p, ByteSpan data) {
    fs::create_directories(p.parent_path());
    CHECK(gt3r::write_host_file(p.generic_string(), data));
}
void write(const fs::path& p, std::string_view text) { write(p, ByteSpan(reinterpret_cast<const u8*>(text.data()), text.size())); }

gt3r::Tex1::Image plain(u32 w, u32 h, u32 color) {
    gt3r::Tex1::Image out;
    out.width = w, out.height = h, out.rgba.assign(size_t(w) * h, color);
    return out;
}

struct CourseMachine {
    Session session;
    net::Lobby lobby{session};
    std::map<std::string, net::Lobby::CourseId> courses; // the mod courses here
    CourseMachine() {
        session.set_disc({"gt4", "another game"});
        lobby.identify_course = [this](const std::string& label) {
            const auto it = courses.find(label);
            return it == courses.end() ? net::Lobby::CourseId{} : it->second;
        };
    }
};

} // namespace

TEST(mod_course_records) {
    net::Member m;
    m.course = "own_ring", m.course_digest = std::string(62, 'a') + "09", m.course_name = "Own ring", m.lobby_name = "A lobby";
    const std::optional<net::Member> host = net::decode_member(net::encode_member(m, true)), guest = net::decode_member(net::encode_member(m, false));
    CHECK(host && host->course_digest == m.course_digest && host->course_name == "Own ring" && host->lobby_name == "A lobby");
    CHECK(guest && guest->course_digest == m.course_digest && guest->course_name.empty()); // (the name is the host's to give)
    m.course_digest = "not a digest";
    const std::optional<net::Member> bad = net::decode_member(net::encode_member(m, true));
    CHECK(bad && bad->course_digest.empty() && bad->lobby_name == "A lobby");
}

// The host's mod course: a guest without it, with another make of it, then with the same one.
TEST(mod_course_lobby_needs_the_same_course) {
    Session::set_advertise_lan(false);
    CourseMachine a, b;
    std::string error;
    CHECK(test::on_free_port([&](u16 port) { return a.session.host(port, "One", "", 0, &error); }));
    a.lobby.begin("One");
    CHECK(b.session.join("127.0.0.1:" + std::to_string(a.session.port()), "Two", "", 0, &error));
    b.lobby.begin("Two");
    const auto pump = [&](const std::function<bool()>& done) {
        for (int t = 0; t < 8000; t += 2) {
            a.lobby.poll(), b.lobby.poll();
            if (done()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        return false;
    };
    CHECK(pump([&] { return b.lobby.active() && a.lobby.count() == 2 && b.lobby.count() == 2 && a.lobby.heard(1) && b.lobby.heard(0); }));
    a.courses["own_ring"] = {std::string(64, '1'), "Own ring"};
    a.lobby.change([](net::Member& m) { m.course = "own_ring"; });
    CHECK(pump([&] { return b.lobby.host_member().course == "own_ring"; }));
    // Both sides say who lacks it; the host itself never does.
    CHECK(a.lobby.course_problem(0).empty());
    CHECK(a.lobby.course_problem(1).find("Own ring is not installed") != std::string::npos);
    CHECK(b.lobby.course_problem(b.lobby.my_index()).find("Own ring is not installed") != std::string::npos);
    b.courses["own_ring"] = {std::string(64, '2'), "Own ring"};
    CHECK(pump([&] { return a.lobby.member(1).course_digest == std::string(64, '2'); }));
    CHECK(a.lobby.course_problem(1).find("not the host's version") != std::string::npos);
    b.courses["own_ring"].digest = std::string(64, '1');
    CHECK(pump([&] { return a.lobby.course_problem(1).empty(); }));
    // A course of the disc asks nothing of anyone.
    a.lobby.change([](net::Member& m) { m.course = "tsukuba"; });
    CHECK(pump([&] { return b.lobby.host_member().course == "tsukuba" && b.lobby.host_member().course_digest.empty() && a.lobby.member(1).course_digest.empty(); }));
    CHECK(a.lobby.course_problem(1).empty() && b.lobby.course_problem(b.lobby.my_index()).empty());
}

TEST(mod_course_picture_paths) {
    const auto logo = menu::course_picture_path("image/piece/crs_logo/own_ring.png");
    CHECK(logo && logo->kind == menu::CoursePicture::Logo && logo->label == "own_ring");
    CHECK(!menu::course_picture_path("image/piece/car_logo/own_ring.png"));
    const gt3r::Tex1::Image wide = plain(1000, 500, 0xFF102030u);
    const gt3r::Tex1::Image middle = menu::picture_middle(wide, 580, 180), small = menu::picture_within(wide, 170, 60);
    CHECK(middle.width > 0 && middle.height > 0 && std::abs(double(middle.width) / middle.height - 580.0 / 180) < 0.05);
    CHECK(small.width <= 170 && small.height <= 60 && small.rgba.size() == size_t(small.width) * small.height && small.rgba[0] == 0xFF102030u);
}

TEST(disc_mod_course_places) {
    bool any = false;
    for (const auto& d : test::discs()) {
        const gt3r::Volume::Entry* autumn = d->volume().find("crs/autumn");
        if (d->info().game != Game::GT4 || !autumn) continue;
        any = true;
        const fs::path mods = fs::temp_directory_path() / "gt4r_test_mod_course_places", mod = mods / "own";
        fs::remove_all(mods);
        write(mod / "mod.ini", "[mod]\nname = Own\n");
        write(mod / "courses/own_ring.ini", "[course]\nname = Own ring\ncategory = circuit\ndescription = A ring of ours.\n[pictures]\nphoto = pictures/ring.png\nlogo = ../ring.png\n");
        write(mod / "courses/r_own_ring.ini", "[course]\nname = Own ring, the other way\n");
        write(mod / "courses/autumn_too.ini", "[course]\nname = Autumn too\nbase = autumn\n");
        for (const char* file : {"files/crs/own_ring", "files/crs/r_own_ring"}) write(mod / file, d->volume().read(*autumn));
        const gt3r::Tex1::Image red = plain(640, 448, 0xFF0000FFu);
        write(mod / "pictures/ring.png", gt3r::encode_png(red.width, red.height, red.rgba));
        gt3r::Vfs vfs(&d->volume());
        vfs.set_course_recipes(course::mod_course_recipes(&d->volume()));
        vfs.scan_mods(mods.generic_string(), nullptr);
        const auto read = [&vfs](const std::string& path) { return vfs.read(path); };

        // Arcade's pages and Gran Turismo mode's halls.
        const auto listed = [](script::Vm& vm, const std::string& list, const std::string& label) {
            const script::Value v = vm.lookup(list);
            const std::vector<script::Value>* items = v.items();
            int n = 0;
            if (items)
                for (const script::Value& e : *items) {
                    const script::Value code = e.items() ? e.items()->front() : vm.attribute(e, "code");
                    n += code.kind == script::Kind::String && code.as_string() == label;
                }
            return n;
        };
        {
            Flow f(*d, "US", {}, true, {}, {}, read);
            f.rt->start_project("arcade");
            script::Vm& vm = f.rt->vm();
            const std::string at = "ArcadeProject::CourseData::";
            CHECK(listed(vm, at + "real_crslist", "own_ring") == 1 && listed(vm, at + "real_crslist", "r_own_ring") == 0);
            CHECK(listed(vm, at + "road_crslist", "autumn_too") + listed(vm, at + "real_crslist", "autumn_too") + listed(vm, at + "city_crslist", "autumn_too") == 1);
            CHECK(listed(vm, at + "all_crslist", "own_ring") == 0);
            CHECK(vm.attribute(vm.lookup(at + "own_ring"), "has_reverse").truthy());
            CHECK(f.clean());
        }
        {
            Flow f(*d, "US", {}, true, {}, {}, read);
            f.rt->start_project("gtmode");
            script::Vm& vm = f.rt->vm();
            const std::string at = "GTmodeProject::EventData::";
            CHECK(listed(vm, at + "RealCircuitList", "own_ring") == 1);
            CHECK(listed(vm, at + "CourseEvents", "own_ring") == 1 && listed(vm, at + "CourseEvents", "r_own_ring") == 1 && listed(vm, at + "CourseEvents", "autumn_too") == 1);
        }

        // Pictures: the mod's own, made ones for what it lacks (a path out of the mod is left out), the forward course's.
        db::SpecDb db(read, [&vfs](const std::string& dir) { return vfs.list_dir(dir); }, "american");
        CHECK(db.mod_course("own_ring") && db.mod_course("own_ring")->logo.empty());
        menu::CourseArt art(db, read);
        for (const menu::CoursePicture kind : {menu::CoursePicture::Logo, menu::CoursePicture::Mini, menu::CoursePicture::Map, menu::CoursePicture::MapLarge,
                                               menu::CoursePicture::Card, menu::CoursePicture::Wide, menu::CoursePicture::Photo})
            for (const char* label : {"own_ring", "r_own_ring", "autumn_too"}) {
                const std::shared_ptr<const gt3r::Tex1::Image> p = art.picture(kind, label);
                CHECK(p && p->width > 0 && p->height > 0);
            }
        CHECK((art.picture(menu::CoursePicture::Photo, "own_ring")->rgba[0] & 0xFFFFFF) == 0xFF);
        CHECK((art.picture(menu::CoursePicture::Photo, "r_own_ring")->rgba[0] & 0xFFFFFF) == 0xFF);
        CHECK(!art.picture(menu::CoursePicture::Photo, "autumn"));
        CHECK(art.own_photo("own_ring") && !art.own_photo("autumn_too") && art.movie_of("autumn_too") == "autumn");

        // Its identity online: the same files the same, the pictures and the name no part of it, the drivers' line one.
        const std::string id = net::mod_course_digest(db, read, "own_ring");
        CHECK(id.size() == 64 && net::mod_course_digest(db, read, "own_ring") == id);
        CHECK(net::mod_course_digest(db, read, "autumn").empty() && net::mod_course_digest(db, read, "nowhere").empty());
        const auto other_line = [&](const std::string& path) { return path.ends_with(".ad") ? std::optional<Bytes>(Bytes{1, 2, 3}) : vfs.read(path); };
        CHECK(net::mod_course_digest(db, other_line, "own_ring") != id);
        fs::remove_all(mods);
    }
    if (!any) SKIP("set GT4R_DISC to a Gran Turismo 4 disc");
}
