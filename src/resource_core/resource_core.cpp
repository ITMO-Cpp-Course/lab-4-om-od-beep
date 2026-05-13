#include "resource_core/resource_core.hpp"

#include <cerrno>
#include <cstring>

namespace lab4::resource
{
namespace
{

[[nodiscard]] std::string resource_message(const std::string& action, const std::filesystem::path& path)
{
    return action + " '" + path.string() + "': " + std::strerror(errno);
}

} // namespace

ResourceError::ResourceError(const std::string& message) : std::runtime_error(message) {}

FileHandle::FileHandle(std::filesystem::path path, std::string mode) : path_(std::move(path)), mode_(std::move(mode))
{
    errno = 0;
    file_ = std::fopen(path_.string().c_str(), mode_.c_str());
    if (file_ == nullptr)
    {
        throw ResourceError(resource_message("failed to open", path_));
    }
}

FileHandle::~FileHandle()
{
    if (file_ != nullptr)
    {
        static_cast<void>(std::fclose(file_));
    }
}

FileHandle::FileHandle(FileHandle&& other) noexcept
    : path_(std::move(other.path_)), mode_(std::move(other.mode_)), file_(other.file_)
{
    other.file_ = nullptr;
}

FileHandle& FileHandle::operator=(FileHandle&& other) noexcept
{
    if (this != &other)
    {
        if (file_ != nullptr)
        {
            static_cast<void>(std::fclose(file_));
        }

        path_ = std::move(other.path_);
        mode_ = std::move(other.mode_);
        file_ = other.file_;
        other.file_ = nullptr;
    }

    return *this;
}

bool FileHandle::is_open() const noexcept
{
    return file_ != nullptr;
}

const std::filesystem::path& FileHandle::path() const noexcept
{
    return path_;
}

void FileHandle::write(const std::string& text)
{
    if (file_ == nullptr)
    {
        throw ResourceError("failed to write: file is closed");
    }

    errno = 0;
    const std::size_t written = std::fwrite(text.data(), sizeof(char), text.size(), file_);
    if (written != text.size())
    {
        throw ResourceError(resource_message("failed to write to", path_));
    }

    errno = 0;
    if (std::fflush(file_) != 0)
    {
        throw ResourceError(resource_message("failed to flush", path_));
    }
}

std::string FileHandle::read_all()
{
    if (file_ == nullptr)
    {
        throw ResourceError("failed to read: file is closed");
    }

    errno = 0;
    if (std::fseek(file_, 0, SEEK_SET) != 0)
    {
        throw ResourceError(resource_message("failed to seek", path_));
    }

    std::string result;
    char buffer[4096]{};
    while (true)
    {
        const std::size_t read = std::fread(buffer, sizeof(char), sizeof(buffer), file_);
        result.append(buffer, read);

        if (read < sizeof(buffer))
        {
            if (std::ferror(file_) != 0)
            {
                throw ResourceError(resource_message("failed to read from", path_));
            }
            break;
        }
    }

    return result;
}

void FileHandle::close()
{
    if (file_ == nullptr)
    {
        return;
    }

    errno = 0;
    if (std::fclose(file_) != 0)
    {
        file_ = nullptr;
        throw ResourceError(resource_message("failed to close", path_));
    }

    file_ = nullptr;
}

std::shared_ptr<FileHandle> ResourceManager::open(const std::filesystem::path& path, const std::string& mode)
{
    const std::string key = make_key(path, mode);
    if (const auto iterator = cache_.find(key); iterator != cache_.end())
    {
        if (auto resource = iterator->second.lock())
        {
            return resource;
        }
    }

    auto resource = std::make_shared<FileHandle>(path, mode);
    cache_[key] = resource;
    return resource;
}

std::string ResourceManager::make_key(const std::filesystem::path& path, const std::string& mode)
{
    return std::filesystem::absolute(path).lexically_normal().string() + '\n' + mode;
}

} // namespace lab4::resource
