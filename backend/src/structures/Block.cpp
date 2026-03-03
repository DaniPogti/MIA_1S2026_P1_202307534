#include "structures/Block.h"
#include <cstring>

/**
 * @brief Constructor por defecto de Content
 */
Content::Content() {
    memset(b_name, 0, 12);
    b_inodo = -1;
}

/**
 * @brief Constructor por defecto de FolderBlock
 * Inicializa todos los contenidos vacíos
 */
FolderBlock::FolderBlock() {
    for (int i = 0; i < 4; i++) {
        b_content[i] = Content();
    }
}

/**
 * @brief Constructor por defecto de FileBlock
 * Inicializa el contenido vacío
 */
FileBlock::FileBlock() {
    memset(b_content, 0, 64);
}

/**
 * @brief Constructor por defecto de PointerBlock
 * Inicializa todos los apuntadores a -1 (no usados)
 */
PointerBlock::PointerBlock() {
    for (int i = 0; i < 16; i++) {
        b_pointers[i] = -1;
    }
}
