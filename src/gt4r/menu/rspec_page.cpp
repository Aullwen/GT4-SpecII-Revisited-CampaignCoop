#include "gt4r/menu/rspec_page.h"

#include "gt4r/save/host_files.h"

#include <cstdlib>
#include <string_view>
#include <utility>

namespace gt4r::menu_projects { // (CMakeLists.txt embeds them)
extern const unsigned char kRspecLayout[];
extern const std::size_t kRspecLayout_size;
extern const unsigned char kRspecScript[];
extern const std::size_t kRspecScript_size;
} // namespace gt4r::menu_projects

namespace gt4r::menu::rspec {

FileReader reader(FileReader disc) {
    return [disc = std::move(disc)](const std::string& path) -> std::optional<Bytes> {
        namespace files = menu_projects;
        const std::string_view name = !path.empty() && path[0] == '/' ? std::string_view(path).substr(1) : std::string_view(path);
        const bool layout = name == "projects/rspec/rspec.mproject", code = name == "projects/rspec/rspec.adc";
        if (layout || code) {
            if (const char* folder = std::getenv("GT4R_MENU_PROJECTS"); folder && *folder)
                if (const std::optional<std::string> t = host::read_text(std::string(folder) + "/" + std::string(name.substr(9)))) return Bytes(t->begin(), t->end());
            if (layout) return Bytes(files::kRspecLayout, files::kRspecLayout + files::kRspecLayout_size);
            return Bytes(files::kRspecScript, files::kRspecScript + files::kRspecScript_size);
        }
        return disc ? disc(path) : std::nullopt;
    };
}

} // namespace gt4r::menu::rspec
