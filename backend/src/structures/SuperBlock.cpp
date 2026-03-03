#include "structures/SuperBlock.h"
#include "structures/Inode.h"

/**
 * @brief Constructor por defecto del SuperBlock
 * Inicializa los valores del sistema de archivos EXT2
 */
SuperBlock::SuperBlock() {
    s_filesystem_type = 2;      // EXT2
    s_inodes_count = 0;
    s_blocks_count = 0;
    s_free_blocks_count = 0;
    s_free_inodes_count = 0;
    s_mtime = 0;
    s_umtime = 0;
    s_mnt_count = 0;
    s_magic = 0xEF53;           // Número mágico EXT2/3
    s_inode_s = sizeof(Inode);  // Tamaño del inodo
    s_block_s = 64;             // 64 bytes por bloque
    s_firts_ino = 0;
    s_first_blo = 0;
    s_bm_inode_start = 0;
    s_bm_block_start = 0;
    s_inode_start = 0;
    s_block_start = 0;
}
