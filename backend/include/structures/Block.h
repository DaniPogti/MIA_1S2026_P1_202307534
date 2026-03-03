#ifndef BLOCK_H
#define BLOCK_H

/**
 * @brief Contenido de carpeta
 * Estructura auxiliar para el bloque de carpetas
 */
struct Content {
    char b_name[12];        // Nombre del archivo o carpeta
    int b_inodo;            // Apuntador al inodo asociado (-1 si no se usa)

    /**
     * @brief Constructor por defecto
     */
    Content();
};

/**
 * @brief Bloque de Carpetas (Folder Block)
 * Guarda información sobre archivos y carpetas contenidos.
 * Tamaño: 4 * (12 + 4) = 64 bytes
 */
struct FolderBlock {
    Content b_content[4];   // Array de 4 contenidos

    /**
     * @brief Constructor por defecto
     */
    FolderBlock();
};

/**
 * @brief Bloque de Archivos (File Block)
 * Guarda el contenido de un archivo.
 * Tamaño: 64 bytes
 */
struct FileBlock {
    char b_content[64];     // Contenido del archivo (64 caracteres)

    /**
     * @brief Constructor por defecto
     */
    FileBlock();
};

/**
 * @brief Bloque de Apuntadores (Pointer Block)
 * Guarda apuntadores a otros bloques (para bloques indirectos).
 * Tamaño: 16 * 4 = 64 bytes
 */
struct PointerBlock {
    int b_pointers[16];     // Array de 16 apuntadores a bloques

    /**
     * @brief Constructor por defecto
     */
    PointerBlock();
};

#endif // BLOCK_H
