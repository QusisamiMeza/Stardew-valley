#include <iostream>

#include "connection/connection.h"
#include "launcher/launcher.h"
#include "network/client_network.h"

#include "client_app.h"

int main(int argc, char* argv[]) {
    try {
        const ConnectionResult connection = runConnectionWindow(argc, argv);
        if (!connection.confirmed) {
            return 0;
        }

        ClientNetwork network(connection.host.c_str(), connection.port.c_str());
        const LauncherResult result = runLauncher(argc, argv, network);
        if (result.mode == LauncherMode::Cancelled || !result.joinResponse) {
            return 0;
        }

        ClientApp app(network);
        return app.run(result);

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
