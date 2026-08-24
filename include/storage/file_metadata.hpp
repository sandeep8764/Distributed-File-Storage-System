#ifndef DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_HPP
#define DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_HPP

#include <cstdint>
#include <string>

namespace dcs::storage {

enum class FileStatus {
    active,
    archived,
    deleted,
    pending,
    error
};

struct FileMetadata {
    std::string file_id;
    std::string filename;
    std::string owner_id;
    std::uintmax_t file_size = 0;
    std::string checksum;
    std::string created_at;
    std::string updated_at;
    std::string storage_location;
    std::string replication_info;
    FileStatus status = FileStatus::active;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_HPP
