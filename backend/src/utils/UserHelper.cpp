#include "utils/UserHelper.h"
#include <sstream>
#include <algorithm>

std::vector<UserEntry> UserHelper::parse(const std::string& content) {
    std::vector<UserEntry> entries;
    std::istringstream ss(content);
    std::string line;

    while (std::getline(ss, line)) {
        // Eliminar \r 
        if (!line.empty() && line.back() == '\r') line.pop_back();

        UserEntry entry;
        if (line.empty()) {
            entry.empty = true;
            entries.push_back(entry);
            continue;
        }

        // Dividir por ,
        std::vector<std::string> parts;
        std::istringstream ls(line);
        std::string tok;
        while (std::getline(ls, tok, ',')) parts.push_back(tok);

        if (parts.size() < 3) {
            entry.empty = true;  // línea malformada ignorar
            entries.push_back(entry);
            continue;
        }

        try { entry.uid = std::stoi(parts[0]); }
        catch (...) { entry.uid = 0; }

        entry.type = (parts[1].empty() ? 0 : parts[1][0]);
        entry.name = parts[2];

        if (entry.type == 'U' && parts.size() >= 5) {
            entry.grp  = parts[3];
            entry.pass = parts[4];
        }
        entries.push_back(entry);
    }
    return entries;
}

std::string UserHelper::serialize(const std::vector<UserEntry>& entries) {
    std::ostringstream ss;
    for (const auto& e : entries) {
        if (e.empty) {
            ss << "\n";
            continue;
        }
        ss << e.uid << "," << e.type << "," << e.name;
        if (e.type == 'U') {
            ss << "," << e.grp << "," << e.pass;
        }
        ss << "\n";
    }
    return ss.str();
}

int UserHelper::maxUid(const std::vector<UserEntry>& entries) {
    int m = 1;
    for (const auto& e : entries) {
        if (!e.empty && e.uid > m) m = e.uid;
    }
    return m;
}

const UserEntry* UserHelper::findGroup(const std::vector<UserEntry>& entries,
                                        const std::string& name) {
    for (const auto& e : entries) {
        if (!e.empty && e.uid != 0 && e.type == 'G' && e.name == name)
            return &e;
    }
    return nullptr;
}

const UserEntry* UserHelper::findUser(const std::vector<UserEntry>& entries,
                                       const std::string& name) {
    for (const auto& e : entries) {
        if (!e.empty && e.uid != 0 && e.type == 'U' && e.name == name)
            return &e;
    }
    return nullptr;
}
