#ifndef CLIENT_IDENTITY_H
#define CLIENT_IDENTITY_H

#include <string>

// Maneja la identidad persistente del cliente local.
// Genera un token pseudoaleatorio de 128 bits la primera vez y lo almacena localmente.
class ClientIdentity {
public:
    static std::string get_or_create_token();
};

#endif  // CLIENT_IDENTITY_H
