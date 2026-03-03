#ifndef INODE_H
#define INODE_H

#include <ctime>

/**
 * @brief Inodo (Index Node)
 * Contiene las características e información sobre un fichero (carpeta o archivo).
 */
struct Inode {
    int i_uid;              // UID del usuario propietario
    int i_gid;              // GID del grupo propietario
    int i_s;                // Tamaño del archivo en bytes
    time_t i_atime;         // Última lectura sin modificación
    time_t i_ctime;         // Fecha de creación
    time_t i_mtime;         // Última modificación
    int i_block[15];        // Array de bloques:
                            // [0-11]: Bloques directos
                            // [12]: Bloque simple indirecto
                            // [13]: Bloque doble indirecto
                            // [14]: Bloque triple indirecto
    char i_type;            // Tipo: '1' = Archivo, '0' = Carpeta
    char i_perm[3];         // Permisos UGO en formato octal (ej: "664")

    /**
     * @brief Constructor por defecto
     */
    Inode();
};

#endif // INODE_H
