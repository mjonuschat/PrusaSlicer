// Compiles only when BOSS_FEATURES_DIR points at src/boss/include/boss/test-fixtures. Imports
// projects laid out like the ones BOSS 2.9 saved, with the settings of the fixture features.
#include "Slic3r/Biz/Algorithms/ZipArchive.hpp"
#include "Slic3r/Biz/Config/3mf_legacy.hpp"
#include "Slic3r/Biz/Config/ConfigLegacy.hpp"
#include "Slic3r/Domain/Model.hpp"

#include <boost/algorithm/string/replace.hpp>
#include <boost/filesystem.hpp>
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace Slic3r;
using Biz::Algorithms::ZipArchive;
using Domain::EnumWrapper;
using Domain::Percentage;

namespace fs = boost::filesystem;

namespace {

struct ImportedProject
{
    Domain::Model model;
    Domain::ConfigPackFDM config;
};

// Inserts the text after the first occurrence of the anchor in the named archive entry.
struct Insertion
{
    std::string entry;
    std::string anchor;
    std::string text;
};

// Loads the 2.9 project fdm_roundtrip1.3mf (five extruders) with the insertions applied.
ImportedProject import_project(const std::vector<Insertion>& insertions)
{
    const fs::path temp_dir = fs::temp_directory_path() / fs::unique_path("slic3r-boss-import-%%%%-%%%%");
    fs::create_directories(temp_dir);
    const fs::path file_path = temp_dir / "boss_2_9.3mf";
    {
        ZipArchive source = ZipArchive::open(
            (fs::path(TEST_DATA_DIR) / "fdm_roundtrip1.3mf").string(), ZipArchive::Mode::Read
        );
        ZipArchive target = ZipArchive::open(file_path.string(), ZipArchive::Mode::Write);
        REQUIRE(source.is_open());
        REQUIRE(target.is_open());
        for (int i = 0; i < source.get_num_files(); ++i) {
            mz_zip_archive_file_stat stat;
            REQUIRE(source.stat_file(i, stat));
            std::string data(static_cast<size_t>(stat.m_uncomp_size), '\0');
            REQUIRE(source.extract_entry_to(static_cast<mz_uint>(i), data.data(), data.size()));
            for (const Insertion& insertion : insertions) {
                if (insertion.entry == stat.m_filename) {
                    REQUIRE(data.find(insertion.anchor) != std::string::npos);
                    boost::replace_first(data, insertion.anchor, insertion.anchor + insertion.text);
                }
            }
            REQUIRE(target.add_entry(stat.m_filename, data.data(), data.size()));
        }
        REQUIRE(target.close());
    }

    ImportedProject project;
    Domain::ConfigPack config;
    Biz::LegacyPresetMetadata preset_metadata;
    boost::optional<Semver> version;
    Domain::WipeTowersOnBeds wipe_towers;
    Domain::CustomGCodesOnBeds custom_gcodes;
    Biz::VirtualExtrudersConfig virtual_extruders_config;
    const bool loaded = Slic3rLegacy::load_3mf_legacy(
        file_path.string().c_str(), config, preset_metadata, &project.model, true, version,
        wipe_towers, custom_gcodes, virtual_extruders_config
    );
    boost::system::error_code cleanup_error;
    fs::remove_all(temp_dir, cleanup_error);
    REQUIRE(loaded);
    project.config = std::get<Domain::ConfigPackFDM>(config);
    return project;
}

const std::string PRINT_CONFIG = "Metadata/Slic3r_PE.config";
const std::string MODEL_CONFIG = "Metadata/Slic3r_PE_model.config";
const std::string RANGE_CONFIG = "Metadata/Prusa_Slicer_layer_config_ranges.xml";

Insertion print_settings(const std::string& lines) { return {PRINT_CONFIG, "UTC\n", lines}; }

std::string enum_string(const Domain::ConfigItem& item)
{
    return std::string(item.get<EnumWrapper>().get_string());
}

} // namespace

TEST_CASE("Legacy import keeps the print settings of BOSS features", "[config][boss][fixture]")
{
    const ImportedProject project = import_project({print_settings(
        "; boss_test_fixture_flag = 1\n"
        "; boss_test_fixture_density = 55%\n"
        "; boss_test_fixture_mode = third\n"
    )});

    CHECK(project.config.printer.items.opt("boss_test_fixture_flag").get<bool>());
    CHECK(project.config.print.items.opt("boss_test_fixture_density").get<Percentage>() == Percentage{55.});
    CHECK(enum_string(project.config.print.items.opt("boss_test_fixture_mode")) == "third");
}

TEST_CASE("Legacy import keeps the overrides of BOSS features", "[config][boss][fixture]")
{
    const ImportedProject project = import_project({
        {MODEL_CONFIG,
         "<metadata type=\"object\" key=\"name\" value=\"Shape-Box\"/>\n",
         "<metadata type=\"object\" key=\"boss_test_fixture_density\" value=\"66%\"/>\n"
         "<metadata type=\"object\" key=\"boss_test_fixture_mode\" value=\"second\"/>\n"},
        {MODEL_CONFIG,
         "<metadata type=\"volume\" key=\"name\" value=\"Shape-Box\"/>\n",
         "<metadata type=\"volume\" key=\"boss_test_fixture_density\" value=\"77%\"/>\n"},
        {RANGE_CONFIG,
         "<range min_z=\"0\" max_z=\"2\">\n",
         "<option opt_key=\"boss_test_fixture_density\">88%</option>\n"},
    });

    REQUIRE(project.model.objects.size() == 2);
    const Domain::ModelObject& object = *project.model.objects.front();
    const auto object_density = object.object_settings.overrides.get("boss_test_fixture_density");
    REQUIRE(object_density);
    CHECK(object_density->get<Percentage>() == Percentage{66.});
    const auto object_mode = object.object_settings.overrides.get("boss_test_fixture_mode");
    REQUIRE(object_mode);
    CHECK(enum_string(*object_mode) == "second");

    const auto volume_density =
        object.volumes.front()->volume_settings.overrides.get("boss_test_fixture_density");
    REQUIRE(volume_density);
    CHECK(volume_density->get<Percentage>() == Percentage{77.});

    const auto& ranges = project.model.objects.back()->layer_config_ranges;
    REQUIRE(ranges.size() == 1);
    const auto range_density = ranges.begin()->second.overrides.get("boss_test_fixture_density");
    REQUIRE(range_density);
    CHECK(range_density->get<Percentage>() == Percentage{88.});
}

TEST_CASE("Legacy import keeps the per-extruder settings of BOSS features", "[config][boss][fixture]")
{
    const ImportedProject project = import_project({print_settings(
        "; boss_test_fixture_slot_mode = first,second,third,second,first\n"
        "; boss_test_fixture_prime = 1,2,3,4,5\n"
        "; filament_boss_test_fixture_prime = nil,20,nil,nil,50\n"
    )});

    const std::vector<std::string> modes{"first", "second", "third", "second", "first"};
    const std::vector<double> primes{1., 20., 3., 4., 50.};
    REQUIRE(project.config.tool.size() == modes.size());
    REQUIRE(project.config.filament.size() == primes.size());
    for (size_t i = 0; i < modes.size(); ++i) {
        const auto mode = project.config.tool[i].overrides.get("boss_test_fixture_slot_mode");
        REQUIRE(mode);
        CHECK(enum_string(*mode) == modes[i]);
        // The value belongs to the tool, the filament does not override it.
        CHECK_FALSE(project.config.filament[i].overrides.get("boss_test_fixture_slot_mode"));
        CHECK(project.config.filament[i].items.opt("boss_test_fixture_prime").get<double>() == primes[i]);
    }
}

TEST_CASE("Legacy import keeps the fill patterns of BOSS features", "[config][boss][fixture]")
{
    const ImportedProject project = import_project({
        {PRINT_CONFIG, "; fill_pattern = ", "boss-test-fill-fixture\n; ignored = "},
        {MODEL_CONFIG,
         "<metadata type=\"object\" key=\"name\" value=\"Shape-Box\"/>\n",
         "<metadata type=\"object\" key=\"fill_pattern\" value=\"boss-test-fill-fixture\"/>\n"},
    });

    CHECK(enum_string(project.config.print.items.opt("fill_pattern")) == "boss-test-fill-fixture");
    const auto object_pattern =
        project.model.objects.front()->object_settings.overrides.get("fill_pattern");
    REQUIRE(object_pattern);
    CHECK(enum_string(*object_pattern) == "boss-test-fill-fixture");
}
