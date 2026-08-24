#include "client/cli/command_parser.hpp"
#include "client/network/tcp_client.hpp"

#include <iostream>
#include <string>

int main() {
    std::cout << "Cloud Storage Client Started" << std::endl;

    dcs::client::network::TcpClient client("127.0.0.1", 8080);

    while (true) {
        std::cout << "cloud> ";
        std::string input;
        if (!std::getline(std::cin, input)) {
            break;
        }

        const auto command = dcs::client::cli::parseCommand(input);
        if (command.verb.empty()) {
            continue;
        }

        if (command.verb == "help") {
            dcs::client::cli::printHelp();
            continue;
        }

        if (command.verb == "exit") {
            break;
        }

        if (command.verb == "upload") {
            if (command.arguments.size() != 1) {
                std::cout << "Usage: upload <path>" << std::endl;
                continue;
            }
            if (!client.connectToServer("127.0.0.1", 8080)) {
                std::cout << "Unable to connect to server." << std::endl;
                continue;
            }
            if (client.uploadFile(command.arguments[0])) {
                std::cout << "Upload complete." << std::endl;
            }
            client.close();
            continue;
        }

        if (command.verb == "download") {
            if (command.arguments.size() != 1) {
                std::cout << "Usage: download <filename>" << std::endl;
                continue;
            }
            if (!client.connectToServer("127.0.0.1", 8080)) {
                std::cout << "Unable to connect to server." << std::endl;
                continue;
            }
            const std::string destination = command.arguments[0];
            if (client.downloadFile(command.arguments[0], destination)) {
                std::cout << "Download complete." << std::endl;
            }
            client.close();
            continue;
        }

        if (command.verb == "list") {
            if (!client.connectToServer("127.0.0.1", 8080)) {
                std::cout << "Unable to connect to server." << std::endl;
                continue;
            }
            const auto files = client.listFiles();
            if (files.empty()) {
                std::cout << "No files stored." << std::endl;
            } else {
                for (const auto& file : files) {
                    std::cout << file << std::endl;
                }
            }
            client.close();
            continue;
        }

        if (command.verb == "delete") {
            if (command.arguments.size() != 1) {
                std::cout << "Usage: delete <filename>" << std::endl;
                continue;
            }
            if (!client.connectToServer("127.0.0.1", 8080)) {
                std::cout << "Unable to connect to server." << std::endl;
                continue;
            }
            if (client.deleteFile(command.arguments[0])) {
                std::cout << "Delete request sent." << std::endl;
            }
            client.close();
            continue;
        }

        std::cout << "Unknown command. Type 'help' for usage." << std::endl;
    }

    return 0;
}
