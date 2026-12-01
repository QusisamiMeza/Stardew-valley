#include <exception>
#include <iostream>
#include <string>

#include "config/game_config_parser.h"
#include "config/game_data_parser.h"

#include "server.h"

int main(int argc, char* argv[]) {
    const char* port = (argc >= 2) ? argv[1] : "8080";
    const std::string maps_dir = (argc >= 3) ? argv[2] : DEFAULT_MAPS_DIR;
    const std::string saves_dir = (argc >= 4) ? argv[3] : "saves";
    const std::string config_path = (argc >= 5) ? argv[4] : DEFAULT_CONFIG_PATH;
    const std::string data_path = (argc >= 6) ? argv[5] : DEFAULT_DATA_PATH;

    try {
        GameConfig config = GameConfigParser().load(config_path);
        config.data = GameDataParser().load(data_path);
        ServerApp app(port, maps_dir, saves_dir, config);
        return app.run();
    } catch (const std::exception& err) {
        std::cerr << err.what() << "\n";
        return 1;
    }
}
