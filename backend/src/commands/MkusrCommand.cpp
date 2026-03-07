#include "commands/MkusrCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"

void MkusrCommand::execute() {
    Logger::info("=== Ejecutando comando MKUSR ===");

    if (!rejectUnknownParameters({"user", "pass", "pwd", "grp"})) return;
    if (!hasParameter("user")) { Logger::error("MKUSR: falta -user"); return; }
    if (!hasParameter("grp"))  { Logger::error("MKUSR: falta -grp");  return; }
    if (!hasParameter("pass") && !hasParameter("pwd")) {
        Logger::error("MKUSR: falta -pass"); return;
    }

    auto& session = SessionManager::getInstance();
    if (!session.isLoggedIn()) { Logger::error("MKUSR: no hay sesion activa"); return; }
    if (!session.isRoot())     { Logger::error("MKUSR: solo root puede ejecutar mkusr"); return; }

    std::string user = getParameter("user");
    std::string pass = hasParameter("pass") ? getParameter("pass") : getParameter("pwd");
    std::string grp  = getParameter("grp");

    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(session.getDiskPath(), session.getPartStart(), sb)) {
        Logger::error("MKUSR: no se pudo leer el SuperBloque"); return;
    }
    std::string content = EXT2Helper::readFile(session.getDiskPath(), sb, 1);
    auto entries = UserHelper::parse(content);

    // Verificar que el usuario no exista
    if (UserHelper::findUser(entries, user)) {
        Logger::error("MKUSR: el usuario '" + user + "' ya existe");
        return;
    }
    // Verificar que el grupo exista
    if (!UserHelper::findGroup(entries, grp)) {
        Logger::error("MKUSR: el grupo '" + grp + "' no existe");
        return;
    }

    UserEntry e;
    e.uid  = UserHelper::maxUid(entries) + 1;
    e.type = 'U';
    e.name = user;
    e.grp  = grp;
    e.pass = pass;
    entries.push_back(e);

    std::string newContent = UserHelper::serialize(entries);
    if (!EXT2Helper::writeFile(session.getDiskPath(), session.getPartStart(), 1, newContent)) {
        Logger::error("MKUSR: no se pudo escribir users.txt"); return;
    }
    Logger::success("Usuario '" + user + "' creado con uid=" + std::to_string(e.uid) + " en grupo '" + grp + "'");
}
