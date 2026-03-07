#include "commands/RmusrCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"

void RmusrCommand::execute() {
    Logger::info("=== Ejecutando comando RMUSR ===");

    if (!rejectUnknownParameters({"user"})) return;
    if (!hasParameter("user")) { Logger::error("RMUSR: falta -user"); return; }

    auto& session = SessionManager::getInstance();
    if (!session.isLoggedIn()) { Logger::error("RMUSR: no hay sesion activa"); return; }
    if (!session.isRoot())     { Logger::error("RMUSR: solo root puede ejecutar rmusr"); return; }

    std::string user = getParameter("user");
    if (user == "root") { Logger::error("RMUSR: no se puede eliminar el usuario root"); return; }

    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(session.getDiskPath(), session.getPartStart(), sb)) {
        Logger::error("RMUSR: no se pudo leer el SuperBloque"); return;
    }
    std::string content = EXT2Helper::readFile(session.getDiskPath(), sb, 1);
    auto entries = UserHelper::parse(content);

    bool found = false;
    for (auto& e : entries) {
        if (!e.empty && e.uid != 0 && e.type == 'U' && e.name == user) {
            e.uid = 0;
            found = true;
            break;
        }
    }
    if (!found) { Logger::error("RMUSR: el usuario '" + user + "' no existe"); return; }

    std::string newContent = UserHelper::serialize(entries);
    if (!EXT2Helper::writeFile(session.getDiskPath(), session.getPartStart(), 1, newContent)) {
        Logger::error("RMUSR: no se pudo escribir users.txt"); return;
    }
    Logger::success("Usuario '" + user + "' eliminado");
}
