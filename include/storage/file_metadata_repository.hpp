#ifndef DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_REPOSITORY_HPP
#define DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_REPOSITORY_HPP

#include "storage/file_metadata.hpp"

#include <optional>
#include <string>
#include <vector>

namespace dcs::storage {

class FileMetadataRepository {
public:
    virtual ~FileMetadataRepository() = default;

    virtual bool connect() = 0;
    virtual bool disconnect() = 0;

    virtual bool insert(const FileMetadata& metadata) = 0;
    virtual std::optional<FileMetadata> findById(const std::string& file_id) const = 0;
    virtual std::optional<FileMetadata> findByFilename(const std::string& filename) const = 0;
    virtual std::vector<FileMetadata> listAll() const = 0;
    virtual bool remove(const std::string& file_id) = 0;
    virtual bool update(const FileMetadata& metadata) = 0;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_REPOSITORY_HPP
