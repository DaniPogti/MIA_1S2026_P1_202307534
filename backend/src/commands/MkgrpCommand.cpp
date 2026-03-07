#include "commands/MkgrpCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"

void MkgrpCommand::execute() {
    Logger::info("=== Ejecutando comando MKGRP ===");

    if (!rejectUnknownParameters({"name"})) return;
    if (!hasParameter("name")) { Logger::error("MKGRP: falta -name"); return; }

    auto& session = SessionManager::getInstance();
    if (!session.isLoggedIn()) { Logger::error("MKGRP: no hay sesion activa"); return; }
    if (!session.isRoot())     { Logger::error("MKGRP: solo el usuario root puede ejecutar mkgrp"); return; }

    std::string name = getParameter("name");

    // Leer users.txt
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(session.getDiskPath(), session.getPartStart(), sb)) {
        Logger::error("MKGRP: no se pudo leer el SuperBloque"); return;
    }
    std::string content = EXT2Helper::readFile(session.getDiskPath(), sb, 1);
    auto entries = UserHelper::parse(content);

    // Verificar que no exista ya
    if (UserHelper::findGroup(entries, name)) {
        Logger::error("MKGRP: el grupo '" + name + "' ya existe");
        return;
    }

    // Agregar nueva entrada
    UserEntry e;
    e.uid  = UserHelper::maxUid(entries) + 1;
    e.type = 'G';
    e.name = name;
    entries.push_back(e);

    std::string newContent = UserHelper::serialize(entries);
    if (!EXT2Helper::writeFile(session.getDiskPath(), session.getPartStart(), 1, newContent)) {
        Logger::error("MKGRP: no se pudo escribir users.txt"); return;
    }
    Logger::success("Grupo '" + name + "' creado con uid=" + std::to_string(e.uid));
}
