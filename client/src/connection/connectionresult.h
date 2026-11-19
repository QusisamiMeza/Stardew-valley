#ifndef CONNECTIONRESULT_H
#define CONNECTIONRESULT_H

#include <string>

struct ConnectionResult {
    bool confirmed = false;
    std::string host;
    std::string port;
};

#endif  // CONNECTIONRESULT_H
