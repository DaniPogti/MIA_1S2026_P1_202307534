#include "structures/Block.h"
#include <cstring>


Content::Content() {
    memset(b_name, 0, 12);
    b_inodo = -1;
}

FolderBlock::FolderBlock() {
    for (int i = 0; i < 4; i++) {
        b_content[i] = Content();
    }
}

FileBlock::FileBlock() {
    memset(b_content, 0, 64);
}

PointerBlock::PointerBlock() {
    for (int i = 0; i < 16; i++) {
        b_pointers[i] = -1;
    }
}
