#include <exception>
#include <iostream>
#include <string>

#include "server.h"

int main(int argc, char* argv[]) {
    const char* port = (argc >= 2) ? argv[1] : "8080";
    const std::string maps_dir = (argc >= 3) ? argv[2] : "assets/maps";
    const std::string saves_dir = (argc >= 4) ? argv[3] : "saves";

    try {
        ServerApp app(port, maps_dir, saves_dir);
        return app.run();
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n";
        return 1;
    }
}
