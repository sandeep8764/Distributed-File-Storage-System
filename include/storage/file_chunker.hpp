#ifndef DISTRIBUTED_CLOUD_STORAGE_FILE_CHUNKER_HPP
#define DISTRIBUTED_CLOUD_STORAGE_FILE_CHUNKER_HPP

#include "storage/storage_node_manager.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace dcs::storage {

struct ChunkMetadata {
    std::string file_id;
    std::string chunk_id;
    std::size_t chunk_index = 0;
    std::size_t chunk_size = 0;
    std::string checksum;
    std::vector<std::string> replica_locations;
};

struct FileChunk {
    ChunkMetadata metadata;
    std::string data;
};

class ChecksumUtility {
public:
    static std::string computeSha256Hex(const std::string& data);
    static std::string computeSha256HexFromFile(const std::string& file_path, std::size_t offset, std::size_t length);
    static bool verify(const std::string& data, const std::string& expected_checksum);
};

class FileChunker {
public:
    explicit FileChunker(std::size_t chunk_size = 1024 * 1024);

    std::size_t chunkSize() const;
    void setChunkSize(std::size_t chunk_size);

    std::vector<FileChunk> chunkFile(const std::string& source_path, const std::string& file_id) const;
    bool verifyChunk(const FileChunk& chunk) const;
    bool reconstructFile(const std::vector<FileChunk>& chunks, const std::string& output_path) const;
    std::string generateChunkId(const std::string& file_id, std::size_t chunk_index) const;

private:
    std::size_t chunk_size_;
};

class ChunkReplicationManager {
public:
    explicit ChunkReplicationManager(std::size_t replication_factor = 2);

    struct Placement {
        std::string primary_node_id;
        std::vector<std::string> replica_node_ids;
    };

    std::size_t replicationFactor() const;
    Placement planChunkPlacement(const std::vector<StorageNode>& nodes) const;
    bool verifyReplication(const Placement& placement, const std::vector<StorageNode>& nodes) const;
    bool recoverChunkAfterFailure(const std::string& failed_node_id, StorageNodeManager& manager, std::string& recovered_from_node) const;

private:
    std::size_t replication_factor_;
};

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_FILE_CHUNKER_HPP
