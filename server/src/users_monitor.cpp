#include "users_monitor.h"

UsersMonitor::UsersMonitor(): mtx(), online_users() {}

bool UsersMonitor::login(const std::string& username) {
    if (username.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock(mtx);
    return online_users.insert(username).second;
}

void UsersMonitor::logout(const std::string& username) {
    if (username.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mtx);
    online_users.erase(username);
}

bool UsersMonitor::is_online(const std::string& username) {
    if (username.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock(mtx);
    return online_users.count(username) > 0;
}

