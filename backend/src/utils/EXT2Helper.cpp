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
