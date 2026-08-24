

#include "server/network/tcp_server.hpp"

#include <iostream>

int main() {
    std::cout << "Cloud Storage Server Started" << std::endl;

    dcs::server::network::TcpServer server(8080);

    if (!server.start()) {
        return 1;
    }

    while (true) {
        server.runOnce();
    }

    return 0;
}