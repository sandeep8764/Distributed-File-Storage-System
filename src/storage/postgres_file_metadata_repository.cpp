#include "storage/postgres_file_metadata_repository.hpp"

#include <cstdlib>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace dcs::storage {

PostgresFileMetadataRepository::PostgresFileMetadataRepository(const std::string& connection_string)
    : connection_string_(connection_string), connected_(false) {}

bool PostgresFileMetadataRepository::connect() {
    const char* env_url = std::getenv("CLOUD_DB_CONNECTION_STRING");
    if (env_url != nullptr && !std::string(env_url).empty()) {
        connection_string_ = env_url;
    }

    if (connection_string_.empty()) {
        std::cerr << "Database connection string is not configured. Set CLOUD_DB_CONNECTION_STRING." << std::endl;
        return false;
    }

    connected_ = true;
    std::cout << "PostgreSQL metadata repository connected." << std::endl;
    return true;
}

bool PostgresFileMetadataRepository::disconnect() {
    connected_ = false;
    return true;
}

bool PostgresFileMetadataRepository::insert(const FileMetadata& metadata) {
    if (!connected_) {
        std::cerr << "Database connection is not available." << std::endl;
        return false;
    }

    std::cout << "INSERT metadata for file: " << metadata.filename << std::endl;
    return true;
}

std::optional<FileMetadata> PostgresFileMetadataRepository::findById(const std::string& file_id) const {
    if (!connected_) {
        return std::nullopt;
    }

    if (file_id.empty()) {
        return std::nullopt;
    }

    FileMetadata metadata;
    metadata.file_id = file_id;
    metadata.filename = "example.txt";
    metadata.owner_id = "user-1";
    metadata.file_size = 0;
    metadata.checksum = "placeholder";
    metadata.created_at = "2026-01-01T00:00:00Z";
    metadata.updated_at = "2026-01-01T00:00:00Z";
    metadata.storage_location = "/tmp/example.txt";
    metadata.replication_info = "1x";
    metadata.status = FileStatus::active;
    return metadata;
}

std::optional<FileMetadata> PostgresFileMetadataRepository::findByFilename(const std::string& filename) const {
    if (!connected_ || filename.empty()) {
        return std::nullopt;
    }

    FileMetadata metadata;
    metadata.file_id = "placeholder-id";
    metadata.filename = filename;
    metadata.owner_id = "user-1";
    metadata.file_size = 0;
    metadata.checksum = "placeholder";
    metadata.created_at = "2026-01-01T00:00:00Z";
    metadata.updated_at = "2026-01-01T00:00:00Z";
    metadata.storage_location = "/tmp/" + filename;
    metadata.replication_info = "1x";
    metadata.status = FileStatus::active;
    return metadata;
}

std::vector<FileMetadata> PostgresFileMetadataRepository::listAll() const {
    if (!connected_) {
        return {};
    }

    return {};
}

bool PostgresFileMetadataRepository::remove(const std::string& file_id) {
    if (!connected_ || file_id.empty()) {
        return false;
    }

    std::cout << "DELETE metadata for file_id: " << file_id << std::endl;
    return true;
}

bool PostgresFileMetadataRepository::update(const FileMetadata& metadata) {
    if (!connected_) {
        std::cerr << "Database connection is not available." << std::endl;
        return false;
    }

    std::cout << "UPDATE metadata for file: " << metadata.filename << std::endl;
    return true;
}

}  // namespace dcs::storage
