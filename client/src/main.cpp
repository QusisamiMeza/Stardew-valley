#include <iostream>

#include "launcher/launcher.h"
#include "network/client_network.h"

#include "client_app.h"

int main(int argc, char* argv[]) {
    // Esto provisional, se tiene que sacar
    const char* hostname = (argc >= 2) ? argv[1] : "127.0.0.1";
    const char* servername = (argc >= 3) ? argv[2] : "8080";

    try {

        ClientNetwork network(hostname, servername);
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
