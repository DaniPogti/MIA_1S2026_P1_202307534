#ifndef BLOCK_H
#define BLOCK_H

/**
 * @brief 
 */
struct Content {
    char b_name[12];        // Nombre del archivo o carpeta
    int b_inodo;            // Apuntador al inodo asociado -1 si no se usa

    /**
     * @brief 
     */
    Content();
};

/**
 * @brief Bloque de Carpetas 
 * Tamaño 4 * (12 + 4) = 64 bytes
 */
struct FolderBlock {
    Content b_content[4];   // Array de 4 contenidos

    /**
     * @brief
     */
    FolderBlock();
};

/**
 * @brief Bloque de Archivos 
 * Tamaño 64 bytes
 */
struct FileBlock {
    char b_content[64];     // Contenido del archivo 64 caracteres

    /**
     * @brief Constructor por defecto
     */
    FileBlock();
};

/**
 * @brief Bloque de Apuntadores
 * Tamaño16 * 4 = 64 bytes
 */
struct PointerBlock {
    int b_pointers[16];     // Array de 16 apuntadores a bloques

    /**
     * @brief 
     */
    PointerBlock();
};

#endif // BLOCK_H
