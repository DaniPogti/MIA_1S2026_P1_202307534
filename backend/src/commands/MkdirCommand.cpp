#include "commands/MkdirCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"
#include "structures/Inode.h"
#include <string>

static void splitPath(const std::string& fullPath,
                      std::string& parentOut, std::string& nameOut) {
    size_t lastSlash = fullPath.rfind('/');
    if (lastSlash == std::string::npos || lastSlash == 0) {
        parentOut = "/";
        nameOut   = (lastSlash == std::string::npos) ? fullPath : fullPath.substr(1);
    } else {
        parentOut = fullPath.substr(0, lastSlash);
        nameOut   = fullPath.substr(lastSlash + 1);
    }
}

bool MkdirCommand::validateParameters() {
    if (!rejectUnknownParameters({"path", "p"})) return false;
    if (!hasParameter("path")) {
        Logger::error("MKDIR: falta parámetro obligatorio -path");
        return false;
    }
    // -p no debe tener valor
    if (hasParameter("p") && !getParameter("p").empty()) {
        Logger::error("MKDIR: el parámetro -p no recibe valor");
        return false;
    }
    return true;
}

void MkdirCommand::execute() {
    Logger::info("=== Ejecutando comando MKDIR ===");
    if (!validateParameters()) return;

    SessionManager& sess = SessionManager::getInstance();
    if (!sess.isLoggedIn()) {
        Logger::error("MKDIR: no hay sesión activa. Ejecuta 'login' primero.");
        return;
    }

    std::string diskPath  = sess.getDiskPath();
    int         partStart = sess.getPartStart();
    bool        recursive = hasParameter("p");
    std::string path      = getParameter("path");

    // Obtener uid/gid del usuario activo desde users.txt
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("MKDIR: partición sin formato EXT2 válido.");
        return;
    }

    std::string usersContent = EXT2Helper::readFile(diskPath, sb, 1);
    auto entries = UserHelper::parse(usersContent);
    int uid = 1, gid = 1;
    const UserEntry* ue = UserHelper::findUser(entries, sess.getUser());
    if (ue) {
        uid = ue->uid;
        const UserEntry* ge = UserHelper::findGroup(entries, ue->grp);
        if (ge) gid = ge->uid;
    }

    if (recursive) {
        // Crear toda la ruta incluyendo el directorio final
        int result = EXT2Helper::ensureDirPath(diskPath, partStart, path, uid, gid, true);
        if (result == -1) {
            Logger::error("MKDIR: no se pudo crear la ruta '" + path + "'");
            return;
        }
        Logger::success("MKDIR: directorio(s) creado(s): " + path);
    } else {
        // Verificar que el padre exista
        std::string parentPath, dirName;
        splitPath(path, parentPath, dirName);

        if (dirName.empty()) {
            Logger::error("MKDIR: ruta inválida '" + path + "'");
            return;
        }

        int parentIdx = EXT2Helper::ensureDirPath(diskPath, partStart, parentPath, uid, gid, false);
        if (parentIdx == -1) {
            Logger::error("MKDIR: no existen las carpetas padres para '" + path +
                          "'. Usa -p para crearlas.");
            return;
        }

        // Verificar que el directorio no exista ya
        if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) return;
        if (EXT2Helper::findInodeByPath(diskPath, sb, path) != -1) {
            Logger::error("MKDIR: ya existe '" + path + "'");
            return;
        }

        int result = EXT2Helper::createDir(diskPath, partStart, parentIdx, dirName, uid, gid);
        if (result == -1) {
            Logger::error("MKDIR: error al crear directorio '" + path + "'");
            return;
        }
        Logger::success("MKDIR: directorio creado: " + path);
    }
}
