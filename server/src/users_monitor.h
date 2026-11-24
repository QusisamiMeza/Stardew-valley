#ifndef USERS_MONITOR_H
#define USERS_MONITOR_H

#include <mutex>
#include <set>
#include <string>

// Protege el conjunto global de usuarios actualmente autenticados en el servidor.
class UsersMonitor {
public:
    UsersMonitor();

    // Registra al usuario como conectado. Retorna false si ya estaba online.
    bool login(const std::string& username);

    // Desregistra al usuario cuando sale del juego o se desconecta.
    void logout(const std::string& username);

    // Consulta si un usuario esta actualmente online en el servidor.
    bool is_online(const std::string& username);

    UsersMonitor(const UsersMonitor&) = delete;
    UsersMonitor& operator=(const UsersMonitor&) = delete;
    UsersMonitor(UsersMonitor&&) = delete;
    UsersMonitor& operator=(UsersMonitor&&) = delete;

private:
    std::mutex mtx;
    std::set<std::string> online_users;
};

#endif  // USERS_MONITOR_H

