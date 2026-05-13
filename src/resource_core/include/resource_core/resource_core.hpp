#pragma once

#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace lab4::resource
{

class ResourceError final : public std::runtime_error
{
  public:
    explicit ResourceError(const std::string& message);
};

class FileHandle final
{
  public:
    explicit FileHandle(std::filesystem::path path, std::string mode = "r");
    ~FileHandle();

    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    FileHandle(FileHandle&& other) noexcept;
    FileHandle& operator=(FileHandle&& other) noexcept;

    [[nodiscard]] bool is_open() const noexcept;
    [[nodiscard]] const std::filesystem::path& path() const noexcept;

    void write(const std::string& text);
    [[nodiscard]] std::string read_all();
    void close();

  private:
    std::filesystem::path path_;
    std::string mode_;
    std::FILE* file_{nullptr};
};

class ResourceManager final
{
  public:
    [[nodiscard]] std::shared_ptr<FileHandle> open(const std::filesystem::path& path, const std::string& mode = "r");

  private:
    [[nodiscard]] static std::string make_key(const std::filesystem::path& path, const std::string& mode);

    std::unordered_map<std::string, std::weak_ptr<FileHandle>> cache_;
};

} // namespace lab4::resource
