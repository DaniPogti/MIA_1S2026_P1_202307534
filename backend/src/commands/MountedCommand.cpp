#include "commands/MountedCommand.h"
#include "utils/Logger.h"
#include "utils/MountManager.h"
#include <iostream>
#include <iomanip>

void MountedCommand::execute() {
    Logger::info("=== Ejecutando comando MOUNTED ===");

    const auto& list = MountManager::getInstance().getAll();

    if (list.empty()) {
        Logger::warning("No hay particiones montadas actualmente");
        return;
    }

    // Encabezado de la tabla
    std::cout << "\n";

    std::cout << "| ID | Disco | Partición |\n";

    for (const auto& mp : list) {
        // Truncar path si es muy largo para que quepa en la tabla
        std::string displayPath = mp.path;
        if (displayPath.size() > 60) {
            displayPath = "..." + displayPath.substr(displayPath.size() - 57);
        }

        std::cout << "| "
                  << std::left << std::setw(8)  << mp.id    << " | "
                  << std::left << std::setw(60) << displayPath << " | "
                  << std::left << std::setw(16) << mp.name  << " |\n";
    }

    std::cout << "\n";

    Logger::info("Total de particiones montadas: "
                 + std::to_string(MountManager::getInstance().count()));
}
