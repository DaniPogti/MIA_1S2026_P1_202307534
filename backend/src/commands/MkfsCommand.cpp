#include "commands/MkfsCommand.h"
#include "utils/Logger.h"
#include "utils/Parser.h"
#include "utils/MountManager.h"
#include "structures/MBR.h"
#include "structures/SuperBlock.h"
#include "structures/Inode.h"
#include "structures/Block.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <cmath>
#include <string>

bool MkfsCommand::validateParameters() {
    if (!rejectUnknownParameters({"id", "type"})) {
        return false;
    }
    if (!hasParameter("id")) {
        Logger::error("Falta parámetro obligatorio: -id");
        return false;
    }
    std::string type = getParameter("type");
    if (!type.empty()) {
        std::string lower = Parser::toLowerCase(type);
        if (lower != "full") {
            Logger::error("Tipo de formateo inválido: '" + type + "'. Use: full");
            return false;
        }
    }
    return true;
}

void MkfsCommand::execute() {
    Logger::info("=== Ejecutando comando MKFS ===");

    if (!validateParameters()) return;

    std::string id   = getParameter("id");
    std::string type = getParameter("type");
    if (type.empty()) type = "full";

    Logger::info("Parámetros:");
    Logger::info("- ID       : " + id);
    Logger::info("- Tipo     : " + type);

    // ── 1. Buscar partición montada ────────────────────────────────────────
    MountedPartition mp;
    if (!MountManager::getInstance().getById(id, mp)) {
        Logger::error("No existe una partición montada con el ID: " + id);
        return;
    }

    // ── 2. Abrir disco y leer MBR ─────────────────────────────────────────
    FILE* disk = fopen(mp.path.c_str(), "rb+");
    if (!disk) {
        Logger::error("No se pudo abrir el disco: " + mp.path);
        return;
    }

    MBR mbr;
    fread(&mbr, sizeof(MBR), 1, disk);

    // Buscar la partición por nombre en el MBR
    int partStart = -1;
    int partSize  = -1;
    for (int i = 0; i < 4; i++) {
        if (std::string(mbr.mbr_partitions[i].part_name) == mp.name) {
            partStart = mbr.mbr_partitions[i].part_start;
            partSize  = mbr.mbr_partitions[i].part_s;
            break;
        }
    }

    if (partStart == -1) {
        Logger::error("No se encontró la partición '" + mp.name + "' en el disco");
        fclose(disk);
        return;
    }

    Logger::info("- Partición: " + mp.name);
    Logger::info("- Inicio   : " + std::to_string(partStart) + " bytes");
    Logger::info("- Tamaño   : " + std::to_string(partSize) + " bytes");

    // ── 3. Calcular número de inodos (n) ───────────────────────────────────
    // Fórmula: tamaño = sizeof(SB) + n + 3n + n*sizeof(Inode) + 3n*64
    //          tamaño - sizeof(SB) = n * (4 + sizeof(Inode) + 192)
    int sbSize    = (int)sizeof(SuperBlock);
    int inodeSize = (int)sizeof(Inode);
    int blockSize = 64;
    int denominator = 4 + inodeSize + 3 * blockSize;
    int n = (int)std::floor((double)(partSize - sbSize) / (double)denominator);

    if (n <= 2) {
        Logger::error("Partición demasiado pequeña para formatear con EXT2 (mínimo necesario para n>2 inodos)");
        fclose(disk);
        return;
    }

    Logger::info("- n inodos : " + std::to_string(n));
    Logger::info("- n bloques: " + std::to_string(3 * n));

    // ── 4. Calcular offsets de cada estructura dentro de la partición ──────
    int bmInodeStart = partStart + sbSize;
    int bmBlockStart = bmInodeStart + n;
    int inodeStart   = bmBlockStart + 3 * n;
    int blockStart   = inodeStart + n * inodeSize;

    // ── 5. Escribir bitmap de inodos (n bytes de '0') ─────────────────────
    fseek(disk, bmInodeStart, SEEK_SET);
    for (int i = 0; i < n; i++) fputc('0', disk);

    // ── 6. Escribir bitmap de bloques (3n bytes de '0') ───────────────────
    fseek(disk, bmBlockStart, SEEK_SET);
    for (int i = 0; i < 3 * n; i++) fputc('0', disk);

    // ── 7. Escribir tabla de inodos vacía ─────────────────────────────────
    Inode emptyInode;  // constructor inicializa i_block = -1
    fseek(disk, inodeStart, SEEK_SET);
    for (int i = 0; i < n; i++) {
        fwrite(&emptyInode, sizeof(Inode), 1, disk);
    }

    // ── 8. Escribir tabla de bloques vacía (3n × 64 bytes) ────────────────
    char emptyBlock[64] = {0};
    fseek(disk, blockStart, SEEK_SET);
    for (int i = 0; i < 3 * n; i++) {
        fwrite(emptyBlock, blockSize, 1, disk);
    }

    // ── 9. Crear estructura raíz del sistema de archivos ──────────────────
    time_t now = time(nullptr);

    // ── Inodo 0: carpeta raíz "/" ──────────────────────────────────────────
    Inode rootInode;
    rootInode.i_uid      = 1;           // usuario root
    rootInode.i_gid      = 1;           // grupo root
    rootInode.i_s        = (int)sizeof(FolderBlock);
    rootInode.i_atime    = now;
    rootInode.i_ctime    = now;
    rootInode.i_mtime    = now;
    rootInode.i_block[0] = 0;           // bloque 0 = folder block de "/"
    for (int i = 1; i < 15; i++) rootInode.i_block[i] = -1;
    rootInode.i_type     = '0';         // carpeta
    rootInode.i_perm[0]  = '6';
    rootInode.i_perm[1]  = '6';
    rootInode.i_perm[2]  = '4';

    fseek(disk, inodeStart, SEEK_SET);
    fwrite(&rootInode, sizeof(Inode), 1, disk);

    // ── Bloque 0: folder block de "/" ─────────────────────────────────────
    FolderBlock rootBlock;
    // Entrada [0]: "." apunta al propio inodo 0
    strncpy(rootBlock.b_content[0].b_name, ".", 12);
    rootBlock.b_content[0].b_inodo = 0;
    // Entrada [1]: ".." apunta al padre (también inodo 0 porque es raíz)
    strncpy(rootBlock.b_content[1].b_name, "..", 12);
    rootBlock.b_content[1].b_inodo = 0;
    // Entrada [2]: "users.txt" apunta al inodo 1
    strncpy(rootBlock.b_content[2].b_name, "users.txt", 12);
    rootBlock.b_content[2].b_inodo = 1;
    // Entrada [3]: vacía
    rootBlock.b_content[3].b_name[0] = '\0';
    rootBlock.b_content[3].b_inodo   = -1;

    fseek(disk, blockStart, SEEK_SET);
    fwrite(&rootBlock, sizeof(FolderBlock), 1, disk);

    // ── Inodo 1: archivo users.txt ─────────────────────────────────────────
    std::string usersContent = "1,G,root\n1,U,root,root,123\n";
    Inode usersInode;
    usersInode.i_uid      = 1;
    usersInode.i_gid      = 1;
    usersInode.i_s        = (int)usersContent.size();
    usersInode.i_atime    = now;
    usersInode.i_ctime    = now;
    usersInode.i_mtime    = now;
    usersInode.i_block[0] = 1;          // bloque 1 = contenido de users.txt
    for (int i = 1; i < 15; i++) usersInode.i_block[i] = -1;
    usersInode.i_type     = '1';        // archivo
    usersInode.i_perm[0]  = '6';
    usersInode.i_perm[1]  = '6';
    usersInode.i_perm[2]  = '4';

    fseek(disk, inodeStart + sizeof(Inode), SEEK_SET);
    fwrite(&usersInode, sizeof(Inode), 1, disk);

    // ── Bloque 1: contenido de users.txt ──────────────────────────────────
    FileBlock usersBlock;
    memset(usersBlock.b_content, 0, 64);
    strncpy(usersBlock.b_content, usersContent.c_str(), 63);

    fseek(disk, blockStart + blockSize, SEEK_SET);  // bloque índice 1
    fwrite(&usersBlock, sizeof(FileBlock), 1, disk);

    // ── 10. Marcar inodos 0 y 1 como usados en el bitmap ─────────────────
    fseek(disk, bmInodeStart, SEEK_SET);
    fputc('1', disk);   // inodo 0 usado
    fputc('1', disk);   // inodo 1 usado

    // ── 11. Marcar bloques 0 y 1 como usados en el bitmap ────────────────
    fseek(disk, bmBlockStart, SEEK_SET);
    fputc('1', disk);   // bloque 0 usado
    fputc('1', disk);   // bloque 1 usado

    // ── 12. Escribir SuperBloque ───────────────────────────────────────────
    SuperBlock sb;
    sb.s_filesystem_type   = 2;
    sb.s_inodes_count      = n;
    sb.s_blocks_count      = 3 * n;
    sb.s_free_blocks_count = 3 * n - 2;
    sb.s_free_inodes_count = n - 2;
    sb.s_mtime             = now;
    sb.s_umtime            = 0;
    sb.s_mnt_count         = 1;
    sb.s_magic             = 0xEF53;
    sb.s_inode_s           = inodeSize;
    sb.s_block_s           = blockSize;
    sb.s_firts_ino         = 2;         // siguiente inodo libre
    sb.s_first_blo         = 2;         // siguiente bloque libre
    sb.s_bm_inode_start    = bmInodeStart;
    sb.s_bm_block_start    = bmBlockStart;
    sb.s_inode_start       = inodeStart;
    sb.s_block_start       = blockStart;

    fseek(disk, partStart, SEEK_SET);
    fwrite(&sb, sizeof(SuperBlock), 1, disk);

    fclose(disk);

    Logger::success("Partición formateada exitosamente con EXT2");
    Logger::info("- ID             : " + id);
    Logger::info("- Disco          : " + mp.path);
    Logger::info("- Partición      : " + mp.name);
    Logger::info("- Total inodos   : " + std::to_string(n));
    Logger::info("- Total bloques  : " + std::to_string(3 * n));
    Logger::info("- Inodos libres  : " + std::to_string(n - 2));
    Logger::info("- Bloques libres : " + std::to_string(3 * n - 2));
    Logger::info("- users.txt creado con usuario root");
}
