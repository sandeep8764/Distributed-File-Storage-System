#include "storage/postgres_config.hpp"

#include <cstdlib>
#include <sstream>
#include <string>

namespace dcs::storage {

PostgresConfig loadPostgresConfigFromEnvironment() {
    PostgresConfig config;
    config.host = std::getenv("CLOUD_DB_HOST") ? std::getenv("CLOUD_DB_HOST") : "localhost";
    config.port = std::getenv("CLOUD_DB_PORT") ? std::getenv("CLOUD_DB_PORT") : "5432";
    config.dbname = std::getenv("CLOUD_DB_NAME") ? std::getenv("CLOUD_DB_NAME") : "cloud_storage";
    config.user = std::getenv("CLOUD_DB_USER") ? std::getenv("CLOUD_DB_USER") : "postgres";
    config.password = std::getenv("CLOUD_DB_PASSWORD") ? std::getenv("CLOUD_DB_PASSWORD") : "";
    return config;
}

std::string buildPostgresConnectionString(const PostgresConfig& config) {
    std::ostringstream stream;
    stream << "host=" << config.host
           << " port=" << config.port
           << " dbname=" << config.dbname
           << " user=" << config.user;
    if (!config.password.empty()) {
        stream << " password=" << config.password;
    }
    return stream.str();
}

}  // namespace dcs::storage
