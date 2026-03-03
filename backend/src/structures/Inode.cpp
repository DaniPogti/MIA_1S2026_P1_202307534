#include "structures/Inode.h"
#include <cstring>

/**
 * @brief Constructor por defecto del Inode
 * Inicializa el inodo vacío
 */
Inode::Inode() {
    i_uid = 0;
    i_gid = 0;
    i_s = 0;
    i_atime = 0;
    i_ctime = 0;
    i_mtime = 0;
    
    // Inicializar todos los bloques como no utilizados (-1)
    for (int i = 0; i < 15; i++) {
        i_block[i] = -1;
    }
    
    i_type = '\0';
    
    // Inicializar permisos vacíos
    memset(i_perm, 0, 3);
}
