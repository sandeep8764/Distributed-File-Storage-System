#include "storage/file_metadata_service.hpp"

#include <memory>
#include <optional>
#include <vector>

namespace dcs::storage {

FileMetadataService::FileMetadataService(std::unique_ptr<FileMetadataRepository> repository)
    : repository_(std::move(repository)) {}

bool FileMetadataService::connect() {
    if (!repository_) {
        return false;
    }
    return repository_->connect();
}

bool FileMetadataService::disconnect() {
    if (!repository_) {
        return false;
    }
    return repository_->disconnect();
}

bool FileMetadataService::insertFileMetadata(const FileMetadata& metadata) {
    if (!repository_) {
        return false;
    }
    return repository_->insert(metadata);
}

std::optional<FileMetadata> FileMetadataService::getFileMetadataById(const std::string& file_id) const {
    if (!repository_) {
        return std::nullopt;
    }
    return repository_->findById(file_id);
}

std::optional<FileMetadata> FileMetadataService::getFileMetadataByFilename(const std::string& filename) const {
    if (!repository_) {
        return std::nullopt;
    }
    return repository_->findByFilename(filename);
}

std::vector<FileMetadata> FileMetadataService::listAllMetadata() const {
    if (!repository_) {
        return {};
    }
    return repository_->listAll();
}

bool FileMetadataService::deleteFileMetadata(const std::string& file_id) {
    if (!repository_) {
        return false;
    }
    return repository_->remove(file_id);
}

bool FileMetadataService::updateFileMetadata(const FileMetadata& metadata) {
    if (!repository_) {
        return false;
    }
    return repository_->update(metadata);
}

}  // namespace dcs::storage
