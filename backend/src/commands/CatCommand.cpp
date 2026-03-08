#include "commands/CatCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "structures/SuperBlock.h"
#include "structures/Inode.h"
#include <set>
#include <string>

bool CatCommand::validateParameters() {
   
    std::set<std::string> valid;
    for (int i = 1; i <= 10; i++) valid.insert("file" + std::to_string(i));

    if (!rejectUnknownParameters(valid)) return false;

    if (!hasParameter("file1")) {
        Logger::error("CAT: se requiere al menos -file1=<ruta>");
        return false;
    }
    return true;
}

void CatCommand::execute() {
    Logger::info("=== Ejecutando comando CAT ===");
    if (!validateParameters()) return;

    // esión activa
    SessionManager& sess = SessionManager::getInstance();
    if (!sess.isLoggedIn()) {
        Logger::error("CAT: no hay sesion activa. Ejecuta 'login' primero.");
        return;
    }

    std::string diskPath  = sess.getDiskPath();
    int         partStart = sess.getPartStart();

    // Leer SuperBloque
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("CAT: la particion no tiene un sistema EXT2 valido.");
        return;
    }

    // Procesar cada -fileN en orden
    bool firstFile = true;
    for (int i = 1; i <= 10; i++) {
        std::string key = "file" + std::to_string(i);
        if (!hasParameter(key)) break;  

        std::string filePath = getParameter(key);

        // Buscar inodo por ruta
        int inodeIdx = EXT2Helper::findInodeByPath(diskPath, sb, filePath);
        if (inodeIdx == -1) {
            Logger::error("CAT: no existe el archivo '" + filePath + "'");
            continue;
        }

        // Verificar archivo activo
        Inode inode;
        if (!EXT2Helper::getInode(diskPath, sb, inodeIdx, inode)) {
            Logger::error("CAT: no se pudo leer el inodo de '" + filePath + "'");
            continue;
        }
        if (inode.i_type != '1') {
            Logger::error("CAT: '" + filePath + "' es un directorio, no un archivo");
            continue;
        }

        // Leer contenido
        std::string content = EXT2Helper::readFile(diskPath, sb, inodeIdx);

        if (!firstFile) Logger::info("---");   
        Logger::success(content);
        firstFile = false;
    }
}
