#include "matches_monitor.h"

MatchesMonitor::MatchesMonitor() {
    matches.emplace(DEFAULT_CODE, std::make_unique<Match>());
}

Match* MatchesMonitor::get_default_match() {
    std::lock_guard<std::mutex> lock(mtx);
    return matches.at(DEFAULT_CODE).get();
}

void MatchesMonitor::stop_all() {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& entry : matches) {
        entry.second->stop();
    }
}

void MatchesMonitor::join_all() {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& entry : matches) {
        entry.second->join();
    }
}
