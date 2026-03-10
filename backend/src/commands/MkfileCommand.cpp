#include "commands/MkfileCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/SuperBlock.h"
#include "structures/Inode.h"
#include <string>
#include <fstream>
#include <sstream>

// Divide "/home/user/docs/a.txt" en parent="/home/user/docs" y name="a.txt"
static void splitPathMkfile(const std::string& fullPath,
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

bool MkfileCommand::validateParameters() {
    if (!rejectUnknownParameters({"path", "r", "size", "cont"})) return false;
    if (!hasParameter("path")) {
        Logger::error("MKFILE: falta parámetro obligatorio -path");
        return false;
    }
    // -r no debe tener valor
    if (hasParameter("r") && !getParameter("r").empty()) {
        Logger::error("MKFILE: el parámetro -r no recibe valor");
        return false;
    }
    // -size no puede ser negativo
    if (hasParameter("size")) {
        try {
            int sz = std::stoi(getParameter("size"));
            if (sz < 0) {
                Logger::error("MKFILE: el parámetro -size no puede ser negativo");
                return false;
            }
        } catch (...) {
            Logger::error("MKFILE: valor inválido para -size: '" + getParameter("size") + "'");
            return false;
        }
    }
    return true;
}

void MkfileCommand::execute() {
    Logger::info("=== Ejecutando comando MKFILE ===");
    if (!validateParameters()) return;

    SessionManager& sess = SessionManager::getInstance();
    if (!sess.isLoggedIn()) {
        Logger::error("MKFILE: no hay sesión activa. Ejecuta 'login' primero.");
        return;
    }

    std::string diskPath  = sess.getDiskPath();
    int         partStart = sess.getPartStart();
    bool        recursive = hasParameter("r");
    std::string path      = getParameter("path");

    // Obtener uid/gid del usuario activo
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("MKFILE: partición sin formato EXT2 válido.");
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

    // Dividir ruta
    std::string parentPath, fileName;
    splitPathMkfile(path, parentPath, fileName);

    if (fileName.empty()) {
        Logger::error("MKFILE: ruta inválida '" + path + "'");
        return;
    }

    // Obtener inodo del padre (creando dirs si -r)
    int parentIdx;
    if (recursive) {
        parentIdx = EXT2Helper::ensureDirPath(diskPath, partStart, parentPath, uid, gid, true);
    } else {
        parentIdx = EXT2Helper::ensureDirPath(diskPath, partStart, parentPath, uid, gid, false);
    }

    if (parentIdx == -1) {
        Logger::error("MKFILE: no existe la ruta padre '" + parentPath +
                      "'. Usa -r para crear los directorios padres.");
        return;
    }

    // Verificar que el archivo no exista ya
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) return;
    if (EXT2Helper::findInodeByPath(diskPath, sb, path) != -1) {
        Logger::error("MKFILE: ya existe '" + path + "'");
        return;
    }

    // Construir contenido
    std::string content;

    if (hasParameter("cont")) {
        // Leer archivo del sistema host (-cont tiene prioridad sobre -size)
        std::string contPath = getParameter("cont");
        std::ifstream hostFile(contPath, std::ios::binary);
        if (!hostFile.is_open()) {
            Logger::error("MKFILE: no se puede abrir el archivo -cont='" + contPath + "'");
            return;
        }
        std::ostringstream oss;
        oss << hostFile.rdbuf();
        content = oss.str();
        Logger::info("MKFILE: leyendo contenido desde '" + contPath + "' (" +
                     std::to_string(content.size()) + " bytes)");
    } else if (hasParameter("size")) {
        int size = std::stoi(getParameter("size"));
        content.reserve(size);
        for (int i = 0; i < size; i++) {
            content += (char)('0' + (i % 10));
        }
    }
    // Si ninguno, contenido vacío (0 bytes)

    // Validar límite de bloques directos (12 × 64 = 768 bytes)
    if ((int)content.size() > 12 * 64) {
        Logger::error("MKFILE: tamaño excede el máximo soportado por bloques directos (768 bytes). "
                      "Recibido: " + std::to_string(content.size()) + " bytes.");
        return;
    }

    // Crear el archivo
    int result = EXT2Helper::createFile(diskPath, partStart, parentIdx, fileName, content, uid, gid);
    if (result == -1) {
        Logger::error("MKFILE: error al crear el archivo '" + path + "'");
        return;
    }

    Logger::success("MKFILE: archivo creado: " + path +
                    " (" + std::to_string(content.size()) + " bytes, inodo " +
                    std::to_string(result) + ")");
}
