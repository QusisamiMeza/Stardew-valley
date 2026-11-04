#include <iostream>

#include "launcher/launcher.h"

#include "client_app.h"

int main(int argc, char* argv[]) {

    const char* hostname = (argc >= 2) ? argv[1] : "127.0.0.1";
    const char* servername = (argc >= 3) ? argv[2] : "8080";

    try {
        const LauncherResult result = runLauncher(argc, argv);
        if (result.mode == LauncherMode::Cancelled) {
            return 0;
        }

        ClientApp app(hostname, servername);
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
