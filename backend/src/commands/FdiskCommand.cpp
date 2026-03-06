#include "commands/FdiskCommand.h"
#include "utils/Logger.h"
#include <fstream>
#include <cstring>
#include <algorithm>
#include <sys/stat.h>
#include <vector>
#include <limits>

FdiskCommand::FdiskCommand() {}

FdiskCommand::~FdiskCommand() {}

std::string FdiskCommand::getName() const {
    return "fdisk";
}

void FdiskCommand::execute() {
    Logger::info("=== Ejecutando comando FDISK ===");
    
    // Validar parámetros
    if (!validateParameters()) {
        return;
    }
    
    // Obtener parámetros
    std::string path = getParameter("path");
    
    // Verificar que el archivo existe
    std::ifstream file(path, std::ios::binary);
    if (!file.good()) {
        Logger::error("El archivo no existe: " + path);
        Logger::error("Debe crear el disco primero con mkdisk");
        file.close();
        return;
    }
    file.close();
    
    // Crear partición
    createPartition(path);
}

bool FdiskCommand::validateParameters() {
    if (!rejectUnknownParameters({"size", "unit", "path", "type", "name", "fit"})) {
        return false;
    }
    // Validar parámetros obligatorios
    if (!hasParameter("size")) {
        Logger::error("Falta el parámetro obligatorio: -size");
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
    
    // Validar size
    std::string sizeStr = getParameter("size");
    try {
        int size = std::stoi(sizeStr);
        if (size <= 0) {
            Logger::error("El tamaño debe ser mayor a 0");
            return false;
        }
    } catch (...) {
        Logger::error("El tamaño debe ser un número entero");
        return false;
    }
    
    // Validar unit (opcional)
    if (hasParameter("unit")) {
        std::string unit = getParameter("unit");
        std::transform(unit.begin(), unit.end(), unit.begin(), ::toupper);
        
        if (unit != "B" && unit != "K" && unit != "M") {
            Logger::error("Unit debe ser B, K o M");
            return false;
        }
    }
    
    // Validar type (opcional)
    if (hasParameter("type")) {
        std::string type = getParameter("type");
        std::transform(type.begin(), type.end(), type.begin(), ::toupper);
        
        if (type != "P" && type != "E" && type != "L") {
            Logger::error("Type debe ser P (primaria), E (extendida) o L (lógica)");
            return false;
        }
    }
    
    // Validar fit (opcional)
    if (hasParameter("fit")) {
        std::string fit = getParameter("fit");
        std::transform(fit.begin(), fit.end(), fit.begin(), ::toupper);
        
        if (fit != "BF" && fit != "FF" && fit != "WF") {
            Logger::error("Fit debe ser BF (Best Fit), FF (First Fit) o WF (Worst Fit)");
            return false;
        }
    }
    
    return true;
}

long long FdiskCommand::getSizeInBytes() {
    std::string sizeStr = getParameter("size");
    long long size = std::stoll(sizeStr);
    
    // Obtener unidad (default: K)
    std::string unit = "K";
    if (hasParameter("unit")) {
        unit = getParameter("unit");
        std::transform(unit.begin(), unit.end(), unit.begin(), ::toupper);
    }
    
    // Convertir a bytes
    if (unit == "B") {
        return size;
    } else if (unit == "K") {
        return size * 1024;
    } else if (unit == "M") {
        return size * 1024 * 1024;
    }
    
    return size * 1024; // Default Kilobytes
}

void FdiskCommand::createPartition(const std::string& path) {
    // Leer MBR
    MBR mbr;
    if (!readMBR(path, mbr)) {
        Logger::error("No se pudo leer el MBR del disco");
        return;
    }
    
    // Obtener parámetros
    std::string name = getParameter("name");
    long long sizeBytes = getSizeInBytes();
    
    // Obtener type (default: P)
    std::string typeStr = "P";
    if (hasParameter("type")) {
        typeStr = getParameter("type");
        std::transform(typeStr.begin(), typeStr.end(), typeStr.begin(), ::toupper);
    }
    
    // Obtener fit (default: WF según enunciado)
    std::string fitStr = "WF";
    if (hasParameter("fit")) {
        fitStr = getParameter("fit");
        std::transform(fitStr.begin(), fitStr.end(), fitStr.begin(), ::toupper);
    }
    
    char fit = 'W'; // Worst Fit por defecto
    if (fitStr == "BF") fit = 'B';
    else if (fitStr == "FF") fit = 'F';
    else if (fitStr == "WF") fit = 'W';
    
    Logger::info("Parámetros:");
    Logger::info("  - Tamaño: " + std::to_string(sizeBytes) + " bytes");
    Logger::info("  - Tipo: " + typeStr);
    Logger::info("  - Ajuste: " + std::string(1, fit) + "F");
    Logger::info("  - Nombre: " + name);
    
    // Verificar que el nombre no exista
    if (partitionNameExists(mbr, name)) {
        Logger::error("Ya existe una partición con el nombre: " + name);
        return;
    }
    
    // Crear según el tipo
    bool success = false;
    if (typeStr == "P") {
        success = createPrimaryPartition(path, mbr, sizeBytes, fit, name);
    } else if (typeStr == "E") {
        success = createExtendedPartition(path, mbr, sizeBytes, fit, name);
    } else if (typeStr == "L") {
        success = createLogicalPartition(path, mbr, sizeBytes, fit, name);
    }
    
    if (success) {
        Logger::success("Partición creada exitosamente: " + name);
    }
}

bool FdiskCommand::createPrimaryPartition(const std::string& path, MBR& mbr,
                                         long long sizeBytes, char fit, const std::string& name) {
    // Verificar que no exceda el límite de 4 particiones primarias + extendida
    int count = countPrimaryAndExtended(mbr);
    if (count >= 4) {
        Logger::error("Ya existen 4 particiones primarias/extendida");
        Logger::error("No se pueden crear más particiones primarias");
        return false;
    }
    
    // Obtener tamaño del disco
    long long diskSize = getFileSize(path);
    if (diskSize <= 0) {
        Logger::error("No se pudo obtener el tamaño del disco");
        return false;
    }
    
    // Buscar espacio libre según el algoritmo de ajuste
    long long start = -1;
    bool found = false;
    
    if (fit == 'F') {
        found = findSpaceFirstFit(mbr, sizeBytes, diskSize, start);
    } else if (fit == 'B') {
        found = findSpaceBestFit(mbr, sizeBytes, diskSize, start);
    } else if (fit == 'W') {
        found = findSpaceWorstFit(mbr, sizeBytes, diskSize, start);
    }
    
    if (!found || start < 0) {
        Logger::error("No hay espacio suficiente para la partición");
        Logger::error("Tamaño solicitado: " + std::to_string(sizeBytes) + " bytes");
        return false;
    }
    
    // Buscar slot vacío en el MBR
    int slotIndex = -1;
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '0' || 
            mbr.mbr_partitions[i].part_s == 0) {
            slotIndex = i;
            break;
        }
    }
    
    if (slotIndex == -1) {
        Logger::error("No hay slots disponibles en el MBR");
        return false;
    }
    
    // Crear la partición
    Partition& partition = mbr.mbr_partitions[slotIndex];
    partition.part_status = '1';
    partition.part_type = 'P';
    partition.part_fit = fit;
    partition.part_start = start;
    partition.part_s = sizeBytes;
    std::strncpy(partition.part_name, name.c_str(), 16);
    partition.part_name[15] = '\0';
    
    // Escribir MBR actualizado
    if (!writeMBR(path, mbr)) {
        Logger::error("No se pudo escribir el MBR");
        return false;
    }
    
    Logger::info("Partición primaria creada:");
    Logger::info("  - Inicio: " + std::to_string(start));
    Logger::info("  - Tamaño: " + std::to_string(sizeBytes) + " bytes");
    
    return true;
}

bool FdiskCommand::createExtendedPartition(const std::string& path, MBR& mbr,
                                          long long sizeBytes, char fit, const std::string& name) {
    // Verificar que no exista ya una partición extendida
    if (hasExtendedPartition(mbr)) {
        Logger::error("Ya existe una partición extendida en este disco");
        Logger::error("Solo puede haber una partición extendida por disco");
        return false;
    }
    
    // Verificar límite de 4 particiones
    int count = countPrimaryAndExtended(mbr);
    if (count >= 4) {
        Logger::error("Ya existen 4 particiones primarias/extendida");
        return false;
    }
    
    // Obtener tamaño del disco
    long long diskSize = getFileSize(path);
    if (diskSize <= 0) {
        Logger::error("No se pudo obtener el tamaño del disco");
        return false;
    }
    
    // Buscar espacio libre
    long long start = -1;
    bool found = false;
    
    if (fit == 'F') {
        found = findSpaceFirstFit(mbr, sizeBytes, diskSize, start);
    } else if (fit == 'B') {
        found = findSpaceBestFit(mbr, sizeBytes, diskSize, start);
    } else if (fit == 'W') {
        found = findSpaceWorstFit(mbr, sizeBytes, diskSize, start);
    }
    
    if (!found || start < 0) {
        Logger::error("No hay espacio suficiente para la partición extendida");
        return false;
    }
    
    // Buscar slot vacío
    int slotIndex = -1;
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '0' || 
            mbr.mbr_partitions[i].part_s == 0) {
            slotIndex = i;
            break;
        }
    }
    
    if (slotIndex == -1) {
        Logger::error("No hay slots disponibles en el MBR");
        return false;
    }
    
    // Crear la partición extendida
    Partition& partition = mbr.mbr_partitions[slotIndex];
    partition.part_status = '1';
    partition.part_type = 'E';
    partition.part_fit = fit;
    partition.part_start = start;
    partition.part_s = sizeBytes;
    std::strncpy(partition.part_name, name.c_str(), 16);
    partition.part_name[15] = '\0';
    
    // Escribir MBR actualizado
    if (!writeMBR(path, mbr)) {
        Logger::error("No se pudo escribir el MBR");
        return false;
    }
    
    // Inicializar el primer EBR dentro de la extendida
    EBR firstEBR;
    firstEBR.part_mount = '0';
    firstEBR.part_fit = fit;
    firstEBR.part_start = start + sizeof(EBR);
    firstEBR.part_s = 0;
    firstEBR.part_next = -1;
    std::memset(firstEBR.part_name, 0, 16);
    
    // Escribir primer EBR
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        Logger::error("No se pudo abrir el archivo para escribir EBR");
        return false;
    }
    
    file.seekp(start, std::ios::beg);
    file.write(reinterpret_cast<char*>(&firstEBR), sizeof(EBR));
    file.close();
    
    Logger::info("Partición extendida creada:");
    Logger::info("  - Inicio: " + std::to_string(start));
    Logger::info("  - Tamaño: " + std::to_string(sizeBytes) + " bytes");
    Logger::info("  - Listo para crear particiones lógicas");
    
    return true;
}

bool FdiskCommand::createLogicalPartition(const std::string& path, MBR& mbr,
                                         long long sizeBytes, char fit, const std::string& name) {
    // Buscar la partición extendida
    int extIndex = -1;
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_type == 'E' && mbr.mbr_partitions[i].part_status == '1') {
            extIndex = i;
            break;
        }
    }
    
    if (extIndex == -1) {
        Logger::error("No existe una partición extendida en este disco");
        Logger::error("Debe crear una partición extendida primero");
        return false;
    }
    
    Partition& extPartition = mbr.mbr_partitions[extIndex];
    long long extStart = extPartition.part_start;
    long long extEnd = extStart + extPartition.part_s;
    
    // Abrir archivo para leer/escribir EBRs
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        Logger::error("No se pudo abrir el archivo del disco");
        return false;
    }
    
    // Recorrer la lista de EBRs para encontrar espacio
    long long currentEBRPos = extStart;
    EBR currentEBR;
    EBR previousEBR;
    long long previousEBRPos = -1;
    
    bool isFirstLogical = true;
    
    while (currentEBRPos != -1 && currentEBRPos < extEnd) {
        // Leer EBR actual
        file.seekg(currentEBRPos, std::ios::beg);
        file.read(reinterpret_cast<char*>(&currentEBR), sizeof(EBR));
        
        // Si este EBR está vacío, podemos usarlo
        if (currentEBR.part_mount == '0' || currentEBR.part_s == 0) {
            long long availableStart = currentEBRPos + sizeof(EBR);
            long long availableEnd = (currentEBR.part_next != -1) ? currentEBR.part_next : extEnd;
            long long availableSize = availableEnd - availableStart;
            
            if (availableSize >= sizeBytes) {
                // Crear la partición lógica aquí
                currentEBR.part_mount = '1';
                currentEBR.part_fit = fit;
                currentEBR.part_start = availableStart;
                currentEBR.part_s = sizeBytes;
                std::strncpy(currentEBR.part_name, name.c_str(), 16);
                currentEBR.part_name[15] = '\0';
                
                // Si hay espacio después, crear un nuevo EBR vacío
                long long remainingSpace = availableSize - sizeBytes - sizeof(EBR);
                if (remainingSpace >= sizeof(EBR)) {
                    long long nextEBRPos = availableStart + sizeBytes;
                    currentEBR.part_next = nextEBRPos;
                    
                    // Crear nuevo EBR vacío
                    EBR newEBR;
                    newEBR.part_mount = '0';
                    newEBR.part_fit = fit;
                    newEBR.part_start = nextEBRPos + sizeof(EBR);
                    newEBR.part_s = 0;
                    newEBR.part_next = (currentEBR.part_next != -1 && currentEBR.part_next > nextEBRPos) ? 
                                       currentEBR.part_next : -1;
                    std::memset(newEBR.part_name, 0, 16);
                    
                    // Escribir nuevo EBR
                    file.seekp(nextEBRPos, std::ios::beg);
                    file.write(reinterpret_cast<char*>(&newEBR), sizeof(EBR));
                }
                
                // Escribir EBR actualizado
                file.seekp(currentEBRPos, std::ios::beg);
                file.write(reinterpret_cast<char*>(&currentEBR), sizeof(EBR));
                file.close();
                
                Logger::info("Partición lógica creada:");
                Logger::info("  - Inicio: " + std::to_string(availableStart));
                Logger::info("  - Tamaño: " + std::to_string(sizeBytes) + " bytes");
                Logger::info("  - EBR en: " + std::to_string(currentEBRPos));
                
                return true;
            }
        }
        
        // Avanzar al siguiente EBR
        previousEBRPos = currentEBRPos;
        previousEBR = currentEBR;
        currentEBRPos = currentEBR.part_next;
        isFirstLogical = false;
        
        if (currentEBRPos == -1) break;
    }
    
    file.close();
    Logger::error("No hay espacio suficiente en la partición extendida");
    Logger::error("Tamaño solicitado: " + std::to_string(sizeBytes) + " bytes");
    return false;
}

bool FdiskCommand::findSpaceFirstFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                                    long long& start) {
    // Crear lista de espacios ocupados
    std::vector<std::pair<long long, long long>> occupied;
    occupied.push_back({0, sizeof(MBR)}); // MBR siempre al inicio
    
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' && mbr.mbr_partitions[i].part_s > 0) {
            occupied.push_back({mbr.mbr_partitions[i].part_start, 
                               mbr.mbr_partitions[i].part_start + mbr.mbr_partitions[i].part_s});
        }
    }
    
    // Ordenar por posición de inicio
    std::sort(occupied.begin(), occupied.end());
    
    // Buscar el primer espacio que quepa
    long long searchStart = sizeof(MBR);
    for (const auto& region : occupied) {
        if (region.first > searchStart) {
            long long gap = region.first - searchStart;
            if (gap >= sizeBytes) {
                start = searchStart;
                return true;
            }
        }
        searchStart = std::max(searchStart, region.second);
    }
    
    // Verificar espacio al final
    if (diskSize - searchStart >= sizeBytes) {
        start = searchStart;
        return true;
    }
    
    return false;
}

bool FdiskCommand::findSpaceBestFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                                   long long& start) {
    // Similar a First Fit pero busca el espacio más pequeño que quepa
    std::vector<std::pair<long long, long long>> occupied;
    occupied.push_back({0, sizeof(MBR)});
    
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' && mbr.mbr_partitions[i].part_s > 0) {
            occupied.push_back({mbr.mbr_partitions[i].part_start,
                               mbr.mbr_partitions[i].part_start + mbr.mbr_partitions[i].part_s});
        }
    }
    
    std::sort(occupied.begin(), occupied.end());
    
    long long bestStart = -1;
    long long bestSize = std::numeric_limits<long long>::max();
    
    long long searchStart = sizeof(MBR);
    for (const auto& region : occupied) {
        if (region.first > searchStart) {
            long long gap = region.first - searchStart;
            if (gap >= sizeBytes && gap < bestSize) {
                bestStart = searchStart;
                bestSize = gap;
            }
        }
        searchStart = std::max(searchStart, region.second);
    }
    
    // Verificar espacio al final
    long long finalGap = diskSize - searchStart;
    if (finalGap >= sizeBytes && finalGap < bestSize) {
        bestStart = searchStart;
    }
    
    if (bestStart != -1) {
        start = bestStart;
        return true;
    }
    
    return false;
}

bool FdiskCommand::findSpaceWorstFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                                    long long& start) {
    // Busca el espacio más grande disponible
    std::vector<std::pair<long long, long long>> occupied;
    occupied.push_back({0, sizeof(MBR)});
    
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' && mbr.mbr_partitions[i].part_s > 0) {
            occupied.push_back({mbr.mbr_partitions[i].part_start,
                               mbr.mbr_partitions[i].part_start + mbr.mbr_partitions[i].part_s});
        }
    }
    
    std::sort(occupied.begin(), occupied.end());
    
    long long worstStart = -1;
    long long worstSize = 0;
    
    long long searchStart = sizeof(MBR);
    for (const auto& region : occupied) {
        if (region.first > searchStart) {
            long long gap = region.first - searchStart;
            if (gap >= sizeBytes && gap > worstSize) {
                worstStart = searchStart;
                worstSize = gap;
            }
        }
        searchStart = std::max(searchStart, region.second);
    }
    
    // Verificar espacio al final
    long long finalGap = diskSize - searchStart;
    if (finalGap >= sizeBytes && finalGap > worstSize) {
        worstStart = searchStart;
    }
    
    if (worstStart != -1) {
        start = worstStart;
        return true;
    }
    
    return false;
}

bool FdiskCommand::partitionNameExists(const MBR& mbr, const std::string& name) {
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' && 
            std::string(mbr.mbr_partitions[i].part_name) == name) {
            return true;
        }
    }
    return false;
}

int FdiskCommand::countPrimaryAndExtended(const MBR& mbr) {
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_status == '1' && mbr.mbr_partitions[i].part_s > 0) {
            count++;
        }
    }
    return count;
}

bool FdiskCommand::hasExtendedPartition(const MBR& mbr) {
    for (int i = 0; i < 4; i++) {
        if (mbr.mbr_partitions[i].part_type == 'E' && mbr.mbr_partitions[i].part_status == '1') {
            return true;
        }
    }
    return false;
}

bool FdiskCommand::readMBR(const std::string& path, MBR& mbr) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    file.close();
    
    return true;
}

bool FdiskCommand::writeMBR(const std::string& path, const MBR& mbr) {
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.seekp(0, std::ios::beg);
    file.write(reinterpret_cast<const char*>(&mbr), sizeof(MBR));
    file.close();
    
    return true;
}

long long FdiskCommand::getFileSize(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        return -1;
    }
    return st.st_size;
}
