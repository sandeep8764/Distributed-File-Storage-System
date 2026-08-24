#ifndef DISTRIBUTED_CLOUD_STORAGE_COMMAND_PARSER_HPP
#define DISTRIBUTED_CLOUD_STORAGE_COMMAND_PARSER_HPP

#include <string>
#include <vector>

namespace dcs::client::cli {

struct Command {
    std::string verb;
    std::vector<std::string> arguments;
};

Command parseCommand(const std::string& input);
void printHelp();

}  // namespace dcs::client::cli

#endif  // DISTRIBUTED_CLOUD_STORAGE_COMMAND_PARSER_HPP
