#ifndef DISTRIBUTED_CLOUD_STORAGE_POSTGRES_CONFIG_HPP
#define DISTRIBUTED_CLOUD_STORAGE_POSTGRES_CONFIG_HPP

#include <string>

namespace dcs::storage {

struct PostgresConfig {
    std::string host;
    std::string port;
    std::string dbname;
    std::string user;
    std::string password;
};

PostgresConfig loadPostgresConfigFromEnvironment();
std::string buildPostgresConnectionString(const PostgresConfig& config);

}  // namespace dcs::storage

#endif  // DISTRIBUTED_CLOUD_STORAGE_POSTGRES_CONFIG_HPP
