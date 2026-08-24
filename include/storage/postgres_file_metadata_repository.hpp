#ifndef DISTRIBUTED_CLOUD_STORAGE_POSTGRES_FILE_METADATA_REPOSITORY_HPP
#define DISTRIBUTED_CLOUD_STORAGE_POSTGRES_FILE_METADATA_REPOSITORY_HPP

#include "storage/file_metadata_repository.hpp"

#include <optional>
#include <string>
#include <vector>

namespace dcs::storage {

class PostgresFileMetadataRepository : public FileMetadataRepository {
public:
    explicit PostgresFileMetadataRepository(const std::string& connection_string);

    bool connect() override;
    bool disconnect() override;

    bool insert(const FileMetadata& metadata) override;
    std::optional<FileMetadata> findById(const std::string& file_id) const override;
    std::optional<FileMetadata> findByFilename(const std::string& filename) const override;
    std::vector<FileMetadata> listAll() const override;
    bool remove(const std::string& file_id) override;
    bool update(const FileMetadata& metadata) override;

private:
    std::string connection_string_;
    bool connected_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_POSTGRES_FILE_METADATA_REPOSITORY_HPP
