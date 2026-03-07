#include "commands/LoginCommand.h"
#include "utils/Logger.h"
#include "utils/MountManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "utils/SessionManager.h"
#include "structures/SuperBlock.h"

bool LoginCommand::validateParameters() {
    if (!rejectUnknownParameters({"user", "pass", "pwd", "id"})) return false;
    if (!hasParameter("user")) { Logger::error("LOGIN: falta -user"); return false; }
    if (!hasParameter("id"))   { Logger::error("LOGIN: falta -id");   return false; }
    // Aceptar -pass= o -pwd=
    if (!hasParameter("pass") && !hasParameter("pwd")) {
        Logger::error("LOGIN: falta -pass");
        return false;
    }
    return true;
}

void LoginCommand::execute() {
    Logger::info("=== Ejecutando comando LOGIN ===");
    if (!validateParameters()) return;

    // Verificar si ya hay sesión activa
    if (SessionManager::getInstance().isLoggedIn()) {
        Logger::error("LOGIN: ya hay una sesion activa para el usuario '"
                      + SessionManager::getInstance().getUser() + "'");
        Logger::error("Ejecuta 'logout' primero");
        return;
    }

    std::string user   = getParameter("user");
    std::string pass   = hasParameter("pass") ? getParameter("pass") : getParameter("pwd");
    std::string partId = getParameter("id");

    // Buscar partición montada por id
    MountedPartition mp;
    if (!MountManager::getInstance().getById(partId, mp)) {
        Logger::error("LOGIN: no existe particion montada con id '" + partId + "'");
        return;
    }

    // Obtener partStart
    int partStart = EXT2Helper::findPartitionStart(mp.path, mp.name);
    if (partStart == -1) {
        Logger::error("LOGIN: no se encontro la particion '" + mp.name + "' en el disco");
        return;
    }

    // Leer SuperBloque
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(mp.path, partStart, sb)) {
        Logger::error("LOGIN: la particion no tiene un sistema EXT2 valido. Ejecuta mkfs primero.");
        return;
    }

    // Leer users.txt (inodo 1)
    std::string content = EXT2Helper::readFile(mp.path, sb, 1);
    if (content.empty()) {
        Logger::error("LOGIN: no se pudo leer users.txt");
        return;
    }

    auto entries = UserHelper::parse(content);
    const UserEntry* found = UserHelper::findUser(entries, user);

    if (!found) {
        Logger::error("LOGIN: usuario '" + user + "' no existe");
        return;
    }
    if (found->pass != pass) {
        Logger::error("LOGIN: contraseña incorrecta para el usuario '" + user + "'");
        return;
    }

    // Verificar que el grupo del usuario exista y no esté eliminado
    const UserEntry* grp = UserHelper::findGroup(entries, found->grp);
    if (!grp) {
        Logger::error("LOGIN: el grupo '" + found->grp + "' del usuario no existe o fue eliminado");
        return;
    }

    // Iniciar sesión
    SessionManager::getInstance().doLogin(user, partId, mp.path, mp.name, partStart);
    Logger::success("Sesion iniciada correctamente");
    Logger::info("  Usuario  : " + user);
    Logger::info("  Grupo    : " + found->grp);
    Logger::info("  Particion: " + partId + " (" + mp.name + ")");
}
