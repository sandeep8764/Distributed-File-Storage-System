#ifndef DISTRIBUTED_CLOUD_STORAGE_FILE_MANAGER_HPP
#define DISTRIBUTED_CLOUD_STORAGE_FILE_MANAGER_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace dcs::storage {

class FileManager {
public:
    explicit FileManager(std::string storage_directory = "./storage");

    bool setStorageDirectory(const std::string& storage_directory);
    std::string storageDirectory() const;

    bool fileExists(const std::string& filename) const;
    std::uintmax_t fileSize(const std::string& filename) const;
    std::vector<std::string> listFiles() const;

    bool deleteFile(const std::string& filename);
    bool uploadFile(const std::string& local_path, const std::string& remote_name = "");
    bool downloadFile(const std::string& remote_name, const std::string& local_path) const;

    bool writeDataFromSocket(int socket_fd, const std::string& filename, std::uint64_t expected_size);
    bool sendFileToSocket(int socket_fd, const std::string& filename) const;

private:
    std::string storage_directory_;

    std::string resolveStoragePath(const std::string& filename) const;
    std::string safeFileName(const std::string& filename) const;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_FILE_MANAGER_HPP
