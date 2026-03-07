#include "commands/RmgrpCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"

void RmgrpCommand::execute() {
    Logger::info("=== Ejecutando comando RMGRP ===");

    if (!rejectUnknownParameters({"name"})) return;
    if (!hasParameter("name")) { Logger::error("RMGRP: falta -name"); return; }

    auto& session = SessionManager::getInstance();
    if (!session.isLoggedIn()) { Logger::error("RMGRP: no hay sesion activa"); return; }
    if (!session.isRoot())     { Logger::error("RMGRP: solo root puede ejecutar rmgrp"); return; }

    std::string name = getParameter("name");
    if (name == "root") { Logger::error("RMGRP: no se puede eliminar el grupo root"); return; }

    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(session.getDiskPath(), session.getPartStart(), sb)) {
        Logger::error("RMGRP: no se pudo leer el SuperBloque"); return;
    }
    std::string content = EXT2Helper::readFile(session.getDiskPath(), sb, 1);
    auto entries = UserHelper::parse(content);

    bool found = false;
    for (auto& e : entries) {
        if (!e.empty && e.uid != 0 && e.type == 'G' && e.name == name) {
            e.uid = 0;  // Marcar como eliminado
            found = true;
            break;
        }
    }
    if (!found) { Logger::error("RMGRP: el grupo '" + name + "' no existe"); return; }

    std::string newContent = UserHelper::serialize(entries);
    if (!EXT2Helper::writeFile(session.getDiskPath(), session.getPartStart(), 1, newContent)) {
        Logger::error("RMGRP: no se pudo escribir users.txt"); return;
    }
    Logger::success("Grupo '" + name + "' eliminado");
}
