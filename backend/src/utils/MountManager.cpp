#include "utils/MountManager.h"

// Sufijo del carnet 202307534 → últimos 2 dígitos = "34"
const std::string MountManager::CARNET_SUFFIX = "34";

MountManager& MountManager::getInstance() {
    static MountManager instance;
    return instance;
}

std::string MountManager::generateId(const std::string& diskPath) {
    char letter;
    int  partNumber;

    if (diskToLetter.find(diskPath) == diskToLetter.end()) {
        // Disco nuevo: asignar la siguiente letra y empezar en 1
        letter = nextLetter++;
        diskToLetter[diskPath]  = letter;
        diskPartCount[diskPath] = 1;
        partNumber = 1;
    } else {
        // Disco ya conocido: misma letra, incrementar número de partición
        letter = diskToLetter[diskPath];
        diskPartCount[diskPath]++;
        partNumber = diskPartCount[diskPath];
    }

    // Formato: "34" + número + letra  →  ej. "341A"
    return CARNET_SUFFIX + std::to_string(partNumber) + letter;
}

void MountManager::registerMount(const std::string& id,
                                  const std::string& diskPath,
                                  const std::string& name) {
    MountedPartition mp;
    mp.id   = id;
    mp.path = diskPath;
    mp.name = name;
    mountedList.push_back(mp);
}

bool MountManager::isMounted(const std::string& diskPath,
                               const std::string& name) const {
    for (const auto& mp : mountedList) {
        if (mp.path == diskPath && mp.name == name) {
            return true;
        }
    }
    return false;
}

bool MountManager::getById(const std::string& id,
                            MountedPartition& result) const {
    for (const auto& mp : mountedList) {
        if (mp.id == id) {
            result = mp;
            return true;
        }
    }
    return false;
}

const std::vector<MountedPartition>& MountManager::getAll() const {
    return mountedList;
}

int MountManager::count() const {
    return static_cast<int>(mountedList.size());
}
