#ifndef SUPERBLOCK_H
#define SUPERBLOCK_H

#include <ctime>

/**
 * @brief Súper Bloque (SuperBlock)
 * Contiene información sobre el sistema de archivos EXT2.
 * Solo se escribe 1 vez por partición.
 */
struct SuperBlock {
    int s_filesystem_type;      // Tipo de sistema de archivos (2 para EXT2)
    int s_inodes_count;         // Número total de inodos
    int s_blocks_count;         // Número total de bloques
    int s_free_blocks_count;    // Número de bloques libres
    int s_free_inodes_count;    // Número de inodos libres
    time_t s_mtime;             // Última fecha de montaje
    time_t s_umtime;            // Última fecha de desmontaje
    int s_mnt_count;            // Contador de montajes
    int s_magic;                // Número mágico: 0xEF53
    int s_inode_s;              // Tamaño del inodo
    int s_block_s;              // Tamaño del bloque (64 bytes)
    int s_firts_ino;            // Primer inodo libre
    int s_first_blo;            // Primer bloque libre
    int s_bm_inode_start;       // Inicio del bitmap de inodos
    int s_bm_block_start;       // Inicio del bitmap de bloques
    int s_inode_start;          // Inicio de la tabla de inodos
    int s_block_start;          // Inicio de la tabla de bloques

    /**
     * @brief Constructor por defecto
     */
    SuperBlock();
};

#endif // SUPERBLOCK_H
