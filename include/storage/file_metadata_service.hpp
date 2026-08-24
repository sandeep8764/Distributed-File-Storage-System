#ifndef DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_SERVICE_HPP
#define DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_SERVICE_HPP

#include "storage/file_metadata.hpp"
#include "storage/file_metadata_repository.hpp"

#include <memory>
#include <optional>
#include <vector>

namespace dcs::storage {

class FileMetadataService {
public:
    explicit FileMetadataService(std::unique_ptr<FileMetadataRepository> repository);

    bool connect();
    bool disconnect();

    bool insertFileMetadata(const FileMetadata& metadata);
    std::optional<FileMetadata> getFileMetadataById(const std::string& file_id) const;
    std::optional<FileMetadata> getFileMetadataByFilename(const std::string& filename) const;
    std::vector<FileMetadata> listAllMetadata() const;
    bool deleteFileMetadata(const std::string& file_id);
    bool updateFileMetadata(const FileMetadata& metadata);

private:
    std::unique_ptr<FileMetadataRepository> repository_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_FILE_METADATA_SERVICE_HPP
