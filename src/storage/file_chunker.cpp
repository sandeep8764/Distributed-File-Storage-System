#include "storage/file_chunker.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <istream>
#include <limits>
#include <openssl/evp.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace dcs::storage {
namespace {

std::string toHex(const unsigned char* bytes, std::size_t length) {
    std::ostringstream stream;
    stream << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < length; ++i) {
        stream << std::setw(2) << static_cast<int>(bytes[i]);
    }
    return stream.str();
}

}  // namespace

std::string ChecksumUtility::computeSha256Hex(const std::string& data) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_length = 0;
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr) {
        throw std::runtime_error("Failed to create OpenSSL digest context.");
    }

    EVP_DigestInit_ex(context, EVP_sha256(), nullptr);
    EVP_DigestUpdate(context, data.data(), data.size());
    EVP_DigestFinal_ex(context, digest.data(), &digest_length);
    EVP_MD_CTX_free(context);

    return toHex(digest.data(), digest_length);
}

std::string ChecksumUtility::computeSha256HexFromFile(const std::string& file_path, std::size_t offset, std::size_t length) {
    std::ifstream input(file_path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Unable to open file for checksum calculation: " + file_path);
    }

    input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    std::vector<char> buffer(4096);

    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_length = 0;
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr) {
        throw std::runtime_error("Failed to create OpenSSL digest context for file.");
    }

    EVP_DigestInit_ex(context, EVP_sha256(), nullptr);
    std::size_t remaining = length == 0 ? std::numeric_limits<std::size_t>::max() : length;
    std::size_t processed = 0;
    while (remaining > 0) {
        const std::size_t read_size = std::min<std::size_t>(buffer.size(), remaining);
        input.read(buffer.data(), static_cast<std::streamsize>(read_size));
        const std::streamsize bytes_read = input.gcount();
        if (bytes_read <= 0) {
            break;
        }
        EVP_DigestUpdate(context, buffer.data(), static_cast<std::size_t>(bytes_read));
        processed += static_cast<std::size_t>(bytes_read);
        if (length != 0 && processed >= length) {
            break;
        }
        remaining = length == 0 ? std::numeric_limits<std::size_t>::max() : length - processed;
    }

    EVP_DigestFinal_ex(context, digest.data(), &digest_length);
    EVP_MD_CTX_free(context);
    return toHex(digest.data(), digest_length);
}

bool ChecksumUtility::verify(const std::string& data, const std::string& expected_checksum) {
    return computeSha256Hex(data) == expected_checksum;
}

FileChunker::FileChunker(std::size_t chunk_size) : chunk_size_(chunk_size == 0 ? 1024 * 1024 : chunk_size) {}

std::size_t FileChunker::chunkSize() const {
    return chunk_size_;
}

void FileChunker::setChunkSize(std::size_t chunk_size) {
    chunk_size_ = chunk_size == 0 ? 1024 * 1024 : chunk_size;
}

std::vector<FileChunk> FileChunker::chunkFile(const std::string& source_path, const std::string& file_id) const {
    std::ifstream input(source_path, std::ios::binary);
    if (!input) {
        return {};
    }

    std::vector<FileChunk> chunks;
    std::size_t index = 0;
    while (input) {
        FileChunk chunk;
        chunk.data.resize(chunk_size_);
        input.read(chunk.data.data(), static_cast<std::streamsize>(chunk_size_));
        const std::streamsize read_bytes = input.gcount();
        if (read_bytes <= 0) {
            break;
        }
        chunk.data.resize(static_cast<std::size_t>(read_bytes));
        chunk.metadata.file_id = file_id;
        chunk.metadata.chunk_id = generateChunkId(file_id, index);
        chunk.metadata.chunk_index = index;
        chunk.metadata.chunk_size = chunk.data.size();
        chunk.metadata.checksum = ChecksumUtility::computeSha256Hex(chunk.data);
        chunks.push_back(chunk);
        ++index;
    }

    return chunks;
}

bool FileChunker::verifyChunk(const FileChunk& chunk) const {
    return !chunk.metadata.checksum.empty() && ChecksumUtility::verify(chunk.data, chunk.metadata.checksum);
}

bool FileChunker::reconstructFile(const std::vector<FileChunk>& chunks, const std::string& output_path) const {
    std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }

    for (const auto& chunk : chunks) {
        if (!verifyChunk(chunk)) {
            return false;
        }
        output.write(chunk.data.data(), static_cast<std::streamsize>(chunk.data.size()));
    }
    return output.good();
}

std::string FileChunker::generateChunkId(const std::string& file_id, std::size_t chunk_index) const {
    std::ostringstream stream;
    stream << file_id << ":chunk:" << chunk_index;
    return ChecksumUtility::computeSha256Hex(stream.str());
}

ChunkReplicationManager::ChunkReplicationManager(std::size_t replication_factor)
    : replication_factor_(replication_factor == 0 ? 2 : replication_factor) {}

std::size_t ChunkReplicationManager::replicationFactor() const {
    return replication_factor_;
}

ChunkReplicationManager::Placement ChunkReplicationManager::planChunkPlacement(const std::vector<StorageNode>& nodes) const {
    Placement placement;
    std::vector<StorageNode> healthy_nodes;
    for (const auto& node : nodes) {
        if (node.status == NodeStatus::healthy) {
            healthy_nodes.push_back(node);
        }
    }

    if (healthy_nodes.empty()) {
        return placement;
    }

    placement.primary_node_id = healthy_nodes.front().node_id;
    for (std::size_t i = 1; i < std::min<std::size_t>(replication_factor_, healthy_nodes.size()); ++i) {
        if (healthy_nodes[i].node_id != placement.primary_node_id) {
            placement.replica_node_ids.push_back(healthy_nodes[i].node_id);
        }
    }

    if (placement.replica_node_ids.empty() && healthy_nodes.size() > 1) {
        for (const auto& node : healthy_nodes) {
            if (node.node_id != placement.primary_node_id) {
                placement.replica_node_ids.push_back(node.node_id);
                break;
            }
        }
    }

    return placement;
}

bool ChunkReplicationManager::verifyReplication(const Placement& placement, const std::vector<StorageNode>& nodes) const {
    if (placement.primary_node_id.empty()) {
        return false;
    }

    const auto primary_found = std::find_if(nodes.begin(), nodes.end(), [&placement](const StorageNode& node) {
        return node.node_id == placement.primary_node_id && node.status == NodeStatus::healthy;
    });
    if (primary_found == nodes.end()) {
        return false;
    }

    for (const auto& replica_id : placement.replica_node_ids) {
        const auto replica_found = std::find_if(nodes.begin(), nodes.end(), [&replica_id](const StorageNode& node) {
            return node.node_id == replica_id && node.status == NodeStatus::healthy;
        });
        if (replica_found == nodes.end()) {
            return false;
        }
    }

    return true;
}

bool ChunkReplicationManager::recoverChunkAfterFailure(const std::string& failed_node_id, StorageNodeManager& manager, std::string& recovered_from_node) const {
    const auto failed_node = manager.findNode(failed_node_id);
    if (!failed_node.has_value()) {
        return false;
    }

    manager.markNodeOffline(failed_node_id);
    const auto healthy_nodes = manager.nodes();
    for (const auto& node : healthy_nodes) {
        if (node.node_id != failed_node_id && node.status == NodeStatus::healthy) {
            recovered_from_node = node.node_id;
            return true;
        }
    }

    return false;
}

}  // namespace dcs::storage
