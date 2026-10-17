#include "client_app.h"
#include <iostream>

int main(int argc, char* argv[]) {

    if (argc < 3) {
        std::cerr << "Uso: ./cliente <ip> <puerto>\n";
        return 1;
    }

    try {
        ClientApp app(argv[1], argv[2]);
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
