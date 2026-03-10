#include "utils/EXT2Helper.h"
#include "utils/Logger.h"
#include "structures/MBR.h"
#include "structures/Block.h"
#include "structures/Partition.h"
#include <fstream>
#include <cstring>
#include <sstream>
#include <vector>


bool EXT2Helper::getSuperBlock(const std::string& diskPath, int partStart,
                                SuperBlock& sb) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) return false;
    disk.seekg(partStart, std::ios::beg);
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    if (!disk) return false;
    if (sb.s_magic != 0xEF53) return false;
    return true;
}

bool EXT2Helper::getInode(const std::string& diskPath, const SuperBlock& sb,
                           int inodeIndex, Inode& inode) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) return false;
    int offset = sb.s_inode_start + inodeIndex * sb.s_inode_s;
    disk.seekg(offset, std::ios::beg);
    disk.read(reinterpret_cast<char*>(&inode), sizeof(Inode));
    return (bool)disk;
}

bool EXT2Helper::writeInode(const std::string& diskPath, const SuperBlock& sb,
                             int inodeIndex, const Inode& inode) {
    std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!disk.is_open()) return false;
    int offset = sb.s_inode_start + inodeIndex * sb.s_inode_s;
    disk.seekp(offset, std::ios::beg);
    disk.write(reinterpret_cast<const char*>(&inode), sizeof(Inode));
    return (bool)disk;
}

std::string EXT2Helper::readFile(const std::string& diskPath,
                                  const SuperBlock& sb, int inodeIndex) {
    Inode inode;
    if (!getInode(diskPath, sb, inodeIndex, inode)) return "";

    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) return "";

    std::string content;
    int remaining = inode.i_s;

    // Sólo bloques directos [0-11]
    for (int j = 0; j < 12 && remaining > 0; j++) {
        int blockIdx = inode.i_block[j];
        if (blockIdx == -1) break;

        int offset = sb.s_block_start + blockIdx * sb.s_block_s;
        disk.seekg(offset, std::ios::beg);

        FileBlock fb;
        disk.read(reinterpret_cast<char*>(&fb), sizeof(FileBlock));
        if (!disk) break;

        int toRead = (remaining < sb.s_block_s) ? remaining : sb.s_block_s;
        content.append(fb.b_content, toRead);
        remaining -= toRead;
    }
    return content;
}

bool EXT2Helper::writeFile(const std::string& diskPath, int partStart,
                            int inodeIndex, const std::string& content) {
    // Leer SuperBloque
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("EXT2Helper::writeFile: SuperBloque invalido");
        return false;
    }

    // Leer inodo
    Inode inode;
    if (!getInode(diskPath, sb, inodeIndex, inode)) {
        Logger::error("EXT2Helper::writeFile: no se pudo leer el inodo");
        return false;
    }

    int blockSize   = sb.s_block_s;               // 64
    int blocksNeeded = (int)((content.size() + blockSize - 1) / blockSize);
    if (blocksNeeded > 12) {
        Logger::error("EXT2Helper::writeFile: contenido demasiado grande (max 12*64=768 bytes)");
        return false;
    }

    std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!disk.is_open()) {
        Logger::error("EXT2Helper::writeFile: no se puede abrir el disco");
        return false;
    }

    // Leer bitmap de bloques en memoria
    int bmBlockSize = sb.s_blocks_count;
    std::string bmBlock(bmBlockSize, '0');
    disk.seekg(sb.s_bm_block_start, std::ios::beg);
    disk.read(&bmBlock[0], bmBlockSize);

    // Asignar bloques
    for (int j = 0; j < blocksNeeded; j++) {
        if (inode.i_block[j] == -1) {
            // Buscar primer bloque libre en el bitmap
            int newBlock = -1;
            for (int k = 0; k < bmBlockSize; k++) {
                if (bmBlock[k] == '0') { newBlock = k; break; }
            }
            if (newBlock == -1) {
                Logger::error("EXT2Helper::writeFile: no hay bloques libres");
                return false;
            }
            bmBlock[newBlock] = '1';
            inode.i_block[j]  = newBlock;
            sb.s_free_blocks_count--;
            if (sb.s_first_blo <= newBlock) sb.s_first_blo = newBlock + 1;
        }
        // Escribir chunk de 64 bytes en el bloque
        int chunkStart = j * blockSize;
        int chunkLen   = (int)content.size() - chunkStart;
        if (chunkLen > blockSize) chunkLen = blockSize;

        FileBlock fb;
        memset(fb.b_content, 0, blockSize);
        if (chunkLen > 0)
            memcpy(fb.b_content, content.c_str() + chunkStart, chunkLen);

        int bOffset = sb.s_block_start + inode.i_block[j] * blockSize;
        disk.seekp(bOffset, std::ios::beg);
        disk.write(reinterpret_cast<char*>(&fb), sizeof(FileBlock));
    }

    // Liberar bloques 
    for (int j = blocksNeeded; j < 12; j++) {
        if (inode.i_block[j] == -1) break;
        bmBlock[inode.i_block[j]] = '0';
        sb.s_free_blocks_count++;
        inode.i_block[j] = -1;
    }

    // Actualizar bitmap 
    disk.seekp(sb.s_bm_block_start, std::ios::beg);
    disk.write(bmBlock.c_str(), bmBlockSize);

    // ctualizar inodo 
    inode.i_s = (int)content.size();
    inode.i_mtime = time(nullptr);
    int inodeOffset = sb.s_inode_start + inodeIndex * sb.s_inode_s;
    disk.seekp(inodeOffset, std::ios::beg);
    disk.write(reinterpret_cast<char*>(&inode), sizeof(Inode));

    //Actualizar SuperBloque 
    disk.seekp(partStart, std::ios::beg);
    disk.write(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));

    disk.close();
    return true;
}

int EXT2Helper::findPartitionStart(const std::string& diskPath,
                                    const std::string& partName) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) return -1;
    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    for (int i = 0; i < 4; i++) {
        char name[17] = {0};
        strncpy(name, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(name) == partName && mbr.mbr_partitions[i].part_start > 0)
            return mbr.mbr_partitions[i].part_start;
    }
    return -1;
}

int EXT2Helper::findInodeByPath(const std::string& diskPath, const SuperBlock& sb,
                                 const std::string& path) {
    // Dividir path 
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string token;
    while (std::getline(ss, token, '/')) {
        if (!token.empty()) parts.push_back(token);
    }

    // Empezar en raíz 
    int curInodeIdx = 0;

    if (parts.empty()) return 0;  

    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) return -1;

    for (const auto& part : parts) {
        Inode curInode;
        if (!getInode(diskPath, sb, curInodeIdx, curInode)) return -1;

        if (curInode.i_type != '0') {
            // No es directorio  
            return -1;
        }

        bool found = false;

        // Recorrer bloques directos
        for (int j = 0; j < 12 && !found; j++) {
            int blockIdx = curInode.i_block[j];
            if (blockIdx == -1) break;

            int offset = sb.s_block_start + blockIdx * sb.s_block_s;
            disk.seekg(offset, std::ios::beg);
            FolderBlock fb;
            disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));
            if (!disk) break;

            for (int k = 0; k < 4 && !found; k++) {
                if (fb.b_content[k].b_inodo == -1) continue;
                char entryName[13] = {0};
                strncpy(entryName, fb.b_content[k].b_name, 12);
                if (std::string(entryName) == part) {
                    curInodeIdx = fb.b_content[k].b_inodo;
                    found = true;
                }
            }
        }

        if (!found) return -1;
    }

    return curInodeIdx;
}

// mkdir / mkfile

bool EXT2Helper::writeSuperBlock(const std::string& diskPath, int partStart,
                                  const SuperBlock& sb) {
    std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!disk.is_open()) return false;
    disk.seekp(partStart, std::ios::beg);
    disk.write(reinterpret_cast<const char*>(&sb), sizeof(SuperBlock));
    return (bool)disk;
}

int EXT2Helper::allocateInode(const std::string& diskPath, int partStart) {
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return -1;
    if (sb.s_free_inodes_count <= 0) return -1;

    std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!disk.is_open()) return -1;

    std::string bm(sb.s_inodes_count, '0');
    disk.seekg(sb.s_bm_inode_start, std::ios::beg);
    disk.read(&bm[0], sb.s_inodes_count);

    int idx = -1;
    for (int i = 0; i < sb.s_inodes_count; i++) {
        if (bm[i] == '0') { idx = i; break; }
    }
    if (idx == -1) return -1;

    disk.seekp(sb.s_bm_inode_start + idx, std::ios::beg);
    disk.put('1');

    sb.s_free_inodes_count--;
    if (sb.s_firts_ino <= idx) sb.s_firts_ino = idx + 1;
    disk.seekp(partStart, std::ios::beg);
    disk.write(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));

    return idx;
}

int EXT2Helper::allocateBlock(const std::string& diskPath, int partStart) {
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return -1;
    if (sb.s_free_blocks_count <= 0) return -1;

    std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!disk.is_open()) return -1;

    std::string bm(sb.s_blocks_count, '0');
    disk.seekg(sb.s_bm_block_start, std::ios::beg);
    disk.read(&bm[0], sb.s_blocks_count);

    int idx = -1;
    for (int i = 0; i < sb.s_blocks_count; i++) {
        if (bm[i] == '0') { idx = i; break; }
    }
    if (idx == -1) return -1;

    disk.seekp(sb.s_bm_block_start + idx, std::ios::beg);
    disk.put('1');

    sb.s_free_blocks_count--;
    if (sb.s_first_blo <= idx) sb.s_first_blo = idx + 1;
    disk.seekp(partStart, std::ios::beg);
    disk.write(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));

    return idx;
}

bool EXT2Helper::addDirEntry(const std::string& diskPath, int partStart,
                              int dirInodeIdx, const std::string& name,
                              int childInodeIdx) {
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return false;

    Inode dirInode;
    if (!getInode(diskPath, sb, dirInodeIdx, dirInode)) return false;

    // Buscar slot libre en bloques existentes
    for (int j = 0; j < 12; j++) {
        int blockIdx = dirInode.i_block[j];

        if (blockIdx == -1) {
            // nuevo bloque para el directorio
            int newBlock = allocateBlock(diskPath, partStart);
            if (newBlock == -1) { Logger::error("addDirEntry: sin bloques libres"); return false; }

            if (!getSuperBlock(diskPath, partStart, sb)) return false;

            FolderBlock fb;
            for (int k = 0; k < 4; k++) { fb.b_content[k].b_name[0] = '\0'; fb.b_content[k].b_inodo = -1; }
            strncpy(fb.b_content[0].b_name, name.c_str(), 12);
            fb.b_content[0].b_inodo = childInodeIdx;

            std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
            if (!disk.is_open()) return false;
            int bOff = sb.s_block_start + newBlock * sb.s_block_s;
            disk.seekp(bOff, std::ios::beg);
            disk.write(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));

            dirInode.i_block[j] = newBlock;
            dirInode.i_s += (int)sizeof(FolderBlock);
            dirInode.i_mtime = time(nullptr);
            int iOff = sb.s_inode_start + dirInodeIdx * sb.s_inode_s;
            disk.seekp(iOff, std::ios::beg);
            disk.write(reinterpret_cast<char*>(&dirInode), sizeof(Inode));
            return (bool)disk;
        }

        // Leer bloque existente y buscar slot vacío
        std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
        if (!disk.is_open()) return false;
        int bOff = sb.s_block_start + blockIdx * sb.s_block_s;
        disk.seekg(bOff, std::ios::beg);
        FolderBlock fb;
        disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));

        for (int k = 0; k < 4; k++) {
            if (fb.b_content[k].b_inodo == -1) {
                strncpy(fb.b_content[k].b_name, name.c_str(), 12);
                fb.b_content[k].b_inodo = childInodeIdx;
                disk.seekp(bOff, std::ios::beg);
                disk.write(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));
                return (bool)disk;
            }
        }
    }
    Logger::error("addDirEntry: directorio lleno (max 48 entradas)");
    return false;
}

int EXT2Helper::createDir(const std::string& diskPath, int partStart,
                           int parentInodeIdx, const std::string& name,
                           int uid, int gid) {
    int newInodeIdx = allocateInode(diskPath, partStart);
    if (newInodeIdx == -1) { Logger::error("createDir: sin inodos libres"); return -1; }

    int newBlockIdx = allocateBlock(diskPath, partStart);
    if (newBlockIdx == -1) { Logger::error("createDir: sin bloques libres"); return -1; }

    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return -1;

    time_t now = time(nullptr);

    FolderBlock fb;
    strncpy(fb.b_content[0].b_name, ".", 12);  fb.b_content[0].b_inodo = newInodeIdx;
    strncpy(fb.b_content[1].b_name, "..", 12); fb.b_content[1].b_inodo = parentInodeIdx;
    fb.b_content[2].b_name[0] = '\0'; fb.b_content[2].b_inodo = -1;
    fb.b_content[3].b_name[0] = '\0'; fb.b_content[3].b_inodo = -1;

    {
        std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
        if (!disk.is_open()) return -1;
        int bOff = sb.s_block_start + newBlockIdx * sb.s_block_s;
        disk.seekp(bOff, std::ios::beg);
        disk.write(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));

        Inode dirInode;
        dirInode.i_uid = uid; dirInode.i_gid = gid;
        dirInode.i_s = (int)sizeof(FolderBlock);
        dirInode.i_atime = now; dirInode.i_ctime = now; dirInode.i_mtime = now;
        dirInode.i_block[0] = newBlockIdx;
        for (int i = 1; i < 15; i++) dirInode.i_block[i] = -1;
        dirInode.i_type = '0';
        dirInode.i_perm[0] = '6'; dirInode.i_perm[1] = '6'; dirInode.i_perm[2] = '4';

        int iOff = sb.s_inode_start + newInodeIdx * sb.s_inode_s;
        disk.seekp(iOff, std::ios::beg);
        disk.write(reinterpret_cast<char*>(&dirInode), sizeof(Inode));
    }

    if (!addDirEntry(diskPath, partStart, parentInodeIdx, name, newInodeIdx)) {
        Logger::error("createDir: no se pudo agregar entrada en directorio padre");
        return -1;
    }

    return newInodeIdx;
}

int EXT2Helper::createFile(const std::string& diskPath, int partStart,
                            int parentInodeIdx, const std::string& name,
                            const std::string& content, int uid, int gid) {
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return -1;

    int blockSize = sb.s_block_s;
    int blocksNeeded = content.empty() ? 0
                     : (int)((content.size() + blockSize - 1) / blockSize);

    if (blocksNeeded > 12) {
        Logger::error("createFile: archivo demasiado grande para bloques directos (max 768 bytes)");
        return -1;
    }

    int newInodeIdx = allocateInode(diskPath, partStart);
    if (newInodeIdx == -1) { Logger::error("createFile: sin inodos libres"); return -1; }

    time_t now = time(nullptr);
    Inode fileInode;
    fileInode.i_uid = uid; fileInode.i_gid = gid;
    fileInode.i_s = (int)content.size();
    fileInode.i_atime = now; fileInode.i_ctime = now; fileInode.i_mtime = now;
    for (int i = 0; i < 15; i++) fileInode.i_block[i] = -1;
    fileInode.i_type = '1';
    fileInode.i_perm[0] = '6'; fileInode.i_perm[1] = '6'; fileInode.i_perm[2] = '4';

    for (int j = 0; j < blocksNeeded; j++) {
        int newBlockIdx = allocateBlock(diskPath, partStart);
        if (newBlockIdx == -1) { Logger::error("createFile: sin bloques libres"); return -1; }

        if (!getSuperBlock(diskPath, partStart, sb)) return -1;

        FileBlock fb;
        memset(fb.b_content, 0, blockSize);
        int chunkStart = j * blockSize;
        int chunkLen   = (int)content.size() - chunkStart;
        if (chunkLen > blockSize) chunkLen = blockSize;
        if (chunkLen > 0) memcpy(fb.b_content, content.c_str() + chunkStart, chunkLen);

        std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
        if (!disk.is_open()) return -1;
        int bOff = sb.s_block_start + newBlockIdx * sb.s_block_s;
        disk.seekp(bOff, std::ios::beg);
        disk.write(reinterpret_cast<char*>(&fb), sizeof(FileBlock));

        fileInode.i_block[j] = newBlockIdx;
    }

    if (!getSuperBlock(diskPath, partStart, sb)) return -1;

    {
        std::fstream disk(diskPath, std::ios::binary | std::ios::in | std::ios::out);
        if (!disk.is_open()) return -1;
        int iOff = sb.s_inode_start + newInodeIdx * sb.s_inode_s;
        disk.seekp(iOff, std::ios::beg);
        disk.write(reinterpret_cast<char*>(&fileInode), sizeof(Inode));
    }

    if (!addDirEntry(diskPath, partStart, parentInodeIdx, name, newInodeIdx)) {
        Logger::error("createFile: no se pudo agregar entrada en directorio padre");
        return -1;
    }

    return newInodeIdx;
}

int EXT2Helper::ensureDirPath(const std::string& diskPath, int partStart,
                               const std::string& path, int uid, int gid,
                               bool createMissing) {
    SuperBlock sb;
    if (!getSuperBlock(diskPath, partStart, sb)) return -1;

    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string token;
    while (std::getline(ss, token, '/')) {
        if (!token.empty()) parts.push_back(token);
    }

    int curIdx = 0; // raíz

    for (const auto& part : parts) {
        if (!getSuperBlock(diskPath, partStart, sb)) return -1;

        Inode curInode;
        if (!getInode(diskPath, sb, curIdx, curInode)) return -1;

        int found = -1;
        std::ifstream disk(diskPath, std::ios::binary);
        if (!disk.is_open()) return -1;

        for (int j = 0; j < 12 && found == -1; j++) {
            int blockIdx = curInode.i_block[j];
            if (blockIdx == -1) break;
            int off = sb.s_block_start + blockIdx * sb.s_block_s;
            disk.seekg(off, std::ios::beg);
            FolderBlock fb;
            disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));
            for (int k = 0; k < 4 && found == -1; k++) {
                if (fb.b_content[k].b_inodo == -1) continue;
                char n[13] = {0};
                strncpy(n, fb.b_content[k].b_name, 12);
                if (std::string(n) == part) found = fb.b_content[k].b_inodo;
            }
        }
        disk.close();

        if (found == -1) {
            if (!createMissing) return -1;
            int newIdx = createDir(diskPath, partStart, curIdx, part, uid, gid);
            if (newIdx == -1) return -1;
            curIdx = newIdx;
        } else {
            curIdx = found;
        }
    }

    return curIdx;
}
