#include "commands/MountCommand.h"
#include "utils/Logger.h"
#include "utils/MountManager.h"
#include "structures/MBR.h"
#include <fstream>
#include <cstring>
#include <sys/stat.h>

void MountCommand::execute() {
    Logger::info("=== Ejecutando comando MOUNT ===");

    if (!validateParameters()) {
        return;
    }

    const std::string path = getParameter("path");
    const std::string name = getParameter("name");

    // Verificar que el disco existe
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        Logger::error("El disco no existe: " + path);
        return;
    }

    // Leer el MBR del disco
    std::fstream diskFile(path, std::ios::binary | std::ios::in | std::ios::out);
    if (!diskFile) {
        Logger::error("No se pudo abrir el disco: " + path);
        return;
    }

    MBR mbr;
    diskFile.seekg(0, std::ios::beg);
    diskFile.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    if (!diskFile) {
        Logger::error("Error al leer el MBR del disco");
        diskFile.close();
        return;
    }

    // Buscar la partición 
    int partIndex = -1;
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' &&
            std::string(mbr.mbr_partitions[i].part_name) == name) {
            partIndex = i;
            break;
        }
    }

    if (partIndex == -1) {
        Logger::error("No se encontró la partición '" + name + "' en el disco: " + path);
        diskFile.close();
        return;
    }

    Partition& part = mbr.mbr_partitions[partIndex];

    //solo particiones primarias 
    if (part.part_type != 'P') {
        Logger::error("Solo se pueden montar particiones primarias. '"
                      + name + "' es de tipo '" + std::string(1, part.part_type) + "'");
        diskFile.close();
        return;
    }

    //Verificar que no esté ya montada 
    if (MountManager::getInstance().isMounted(path, name)) {
        Logger::error("La partición '" + name + "' ya está montada");
        diskFile.close();
        return;
    }

    // Generar ID 
    std::string id = MountManager::getInstance().generateId(path);

    //Actualizar la partición en disco 
    int correlative = std::stoi(id.substr(2, id.size() - 3)); // extrae el número del medio
    part.part_correlative = correlative;
    std::memset(part.part_id, 0, sizeof(part.part_id));
    std::strncpy(part.part_id, id.c_str(), sizeof(part.part_id) - 1);

    diskFile.seekp(0, std::ios::beg);
    diskFile.write(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    if (!diskFile) {
        Logger::error("Error al escribir el MBR actualizado en disco");
        diskFile.close();
        return;
    }
    diskFile.close();

    // registrar en memoria RAM
    MountManager::getInstance().registerMount(id, path, name);

    //Mostrar resultado 
    Logger::info("Parámetros:");
    Logger::info("  - Disco : " + path);
    Logger::info("  - Nombre: " + name);
    Logger::success("Partición montada exitosamente");
    Logger::info("  - ID generado     : " + id);
    Logger::info("  - Correlativo     : " + std::to_string(correlative));
}

bool MountCommand::validateParameters() {
    if (!rejectUnknownParameters({"path", "name"})) {
        return false;
    }
    if (!hasParameter("path")) {
        Logger::error("Falta el parámetro obligatorio: -path");
        return false;
    }
    if (!hasParameter("name")) {
        Logger::error("Falta el parámetro obligatorio: -name");
        return false;
    }
    return true;
}
