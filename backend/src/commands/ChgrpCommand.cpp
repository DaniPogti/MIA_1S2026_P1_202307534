#include "commands/ChgrpCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"

void ChgrpCommand::execute() {
    Logger::info("=== Ejecutando comando CHGRP ===");

    if (!rejectUnknownParameters({"user", "grp"})) return;
    if (!hasParameter("user")) { Logger::error("CHGRP: falta -user"); return; }
    if (!hasParameter("grp"))  { Logger::error("CHGRP: falta -grp");  return; }

    auto& session = SessionManager::getInstance();
    if (!session.isLoggedIn()) { Logger::error("CHGRP: no hay sesion activa"); return; }
    if (!session.isRoot())     { Logger::error("CHGRP: solo root puede ejecutar chgrp"); return; }

    std::string user = getParameter("user");
    std::string grp  = getParameter("grp");

    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(session.getDiskPath(), session.getPartStart(), sb)) {
        Logger::error("CHGRP: no se pudo leer el SuperBloque"); return;
    }
    std::string content = EXT2Helper::readFile(session.getDiskPath(), sb, 1);
    auto entries = UserHelper::parse(content);

    // Verificar que el grupo destino exista
    if (!UserHelper::findGroup(entries, grp)) {
        Logger::error("CHGRP: el grupo '" + grp + "' no existe");
        return;
    }

    bool found = false;
    for (auto& e : entries) {
        if (!e.empty && e.uid != 0 && e.type == 'U' && e.name == user) {
            e.grp = grp;
            found = true;
            break;
        }
    }
    if (!found) { Logger::error("CHGRP: el usuario '" + user + "' no existe"); return; }

    std::string newContent = UserHelper::serialize(entries);
    if (!EXT2Helper::writeFile(session.getDiskPath(), session.getPartStart(), 1, newContent)) {
        Logger::error("CHGRP: no se pudo escribir users.txt"); return;
    }
    Logger::success("Usuario '" + user + "' movido al grupo '" + grp + "'");
}
