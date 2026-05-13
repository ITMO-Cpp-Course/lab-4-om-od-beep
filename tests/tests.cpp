#include <catch2/catch_all.hpp>

#include "resource_core/resource_core.hpp"

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace
{

[[nodiscard]] std::filesystem::path make_temp_path(const std::string& name)
{
    const auto path = std::filesystem::temp_directory_path() / ("lab4_resource_" + name + ".txt");
    std::filesystem::remove(path);
    return path;
}

void write_text(const std::filesystem::path& path, const std::string& text)
{
    std::ofstream file(path);
    file << text;
}

} // namespace

TEST_CASE("FileHandle opens and closes a file", "[file_handle]")
{
    const auto path = make_temp_path("open_close");
    write_text(path, "hello");

    lab4::resource::FileHandle handle(path);

    REQUIRE(handle.is_open());
    REQUIRE(handle.path() == path);

    handle.close();

    REQUIRE_FALSE(handle.is_open());
}

TEST_CASE("FileHandle reads and writes file content", "[file_handle]")
{
    const auto path = make_temp_path("read_write");

    {
        lab4::resource::FileHandle handle(path, "w+");
        handle.write("resource data");

        REQUIRE(handle.read_all() == "resource data");
    }

    lab4::resource::FileHandle handle(path);
    REQUIRE(handle.read_all() == "resource data");
}

TEST_CASE("FileHandle transfers ownership on move", "[file_handle]")
{
    const auto path = make_temp_path("move");
    write_text(path, "owned");

    lab4::resource::FileHandle source(path);
    lab4::resource::FileHandle target(std::move(source));

    REQUIRE_FALSE(source.is_open());
    REQUIRE(target.is_open());
    REQUIRE(target.read_all() == "owned");

    const auto second_path = make_temp_path("move_assignment");
    write_text(second_path, "new owner");

    lab4::resource::FileHandle assigned(path);
    assigned = lab4::resource::FileHandle(second_path);

    REQUIRE(assigned.is_open());
    REQUIRE(assigned.read_all() == "new owner");
}

TEST_CASE("FileHandle reports resource errors", "[file_handle]")
{
    const auto missing = make_temp_path("missing_file");

    REQUIRE_THROWS_AS(lab4::resource::FileHandle(missing), lab4::resource::ResourceError);

    const auto path = make_temp_path("closed_error");
    write_text(path, "closed");
    lab4::resource::FileHandle handle(path);
    handle.close();

    REQUIRE_THROWS_AS(handle.read_all(), lab4::resource::ResourceError);
    REQUIRE_THROWS_AS(handle.write("x"), lab4::resource::ResourceError);
}

TEST_CASE("ResourceManager shares alive cached resources", "[resource_manager]")
{
    const auto path = make_temp_path("cache_alive");
    write_text(path, "cached");

    lab4::resource::ResourceManager manager;

    const std::shared_ptr<lab4::resource::FileHandle> first = manager.open(path);
    const std::shared_ptr<lab4::resource::FileHandle> second = manager.open(path);

    REQUIRE(first == second);
    REQUIRE(first.use_count() == 2);
    REQUIRE(second->read_all() == "cached");
}

TEST_CASE("ResourceManager recreates expired cached resources", "[resource_manager]")
{
    const auto path = make_temp_path("cache_expired");
    write_text(path, "first");

    lab4::resource::ResourceManager manager;
    std::weak_ptr<lab4::resource::FileHandle> weak;

    {
        const auto resource = manager.open(path);
        weak = resource;
        REQUIRE_FALSE(weak.expired());
    }

    REQUIRE(weak.expired());

    const auto recreated = manager.open(path);
    REQUIRE(recreated->is_open());
    REQUIRE(recreated->read_all() == "first");
}

TEST_CASE("ResourceManager keeps different modes as different cache entries", "[resource_manager]")
{
    const auto path = make_temp_path("cache_mode");
    write_text(path, "mode");

    lab4::resource::ResourceManager manager;

    const auto read_resource = manager.open(path, "r");
    const auto append_resource = manager.open(path, "a+");

    REQUIRE(read_resource != append_resource);
    REQUIRE(read_resource->read_all() == "mode");
}
