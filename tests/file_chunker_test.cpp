#include "storage/file_chunker.hpp"

#include <filesystem>
#include <fstream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    const fs::path temp_dir = fs::temp_directory_path() / "dcs_chunker_test";
    fs::create_directories(temp_dir);
    const fs::path file_path = temp_dir / "sample.bin";

    std::ofstream file(file_path, std::ios::binary | std::ios::trunc);
    std::string payload;
    payload.resize(2048, 'A');
    file << payload;
    file.close();

    dcs::storage::FileChunker chunker(512);
    const auto chunks = chunker.chunkFile(file_path.string(), "file-123");

    if (chunks.size() != 4) {
        return 1;
    }

    if (!chunker.verifyChunk(chunks[0])) {
        return 2;
    }

    const auto reconstructed = chunker.reconstructFile(chunks, temp_dir / "reconstructed.bin");
    if (!reconstructed) {
        return 3;
    }

    fs::remove_all(temp_dir);
    return 0;
}
