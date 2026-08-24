#include "client/cli/command_parser.hpp"

#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace dcs::client::cli {

Command parseCommand(const std::string& input) {
    Command command;
    if (input.empty()) {
        return command;
    }

    std::istringstream stream(input);
    std::string token;
    if (stream >> token) {
        command.verb = token;
        while (stream >> token) {
            command.arguments.push_back(token);
        }
    }

    return command;
}

void printHelp() {
    std::cout << "Available commands:\n"
              << "  upload <path>\n"
              << "  download <filename>\n"
              << "  list\n"
              << "  delete <filename>\n"
              << "  help\n"
              << "  exit\n";
}

}  // namespace dcs::client::cli
