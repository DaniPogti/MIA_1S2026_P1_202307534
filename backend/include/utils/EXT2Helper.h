#ifndef EXT2HELPER_H
#define EXT2HELPER_H

#include <string>
#include "structures/SuperBlock.h"
#include "structures/Inode.h"

/**
 * Utilidades para leer y escribir archivos dentro de una partición
 */
class EXT2Helper {
public:
    /**
     * Lee el SuperBloque de una partición
     * @param diskPath  Ruta al disco 
     * @param partStart Byte de inicio partición
     * @param sb        [out] SuperBloque leído
     * @return true si se leyó 
     */
    static bool getSuperBlock(const std::string& diskPath, int partStart, SuperBlock& sb);

    /**
     * Lee el inodo pos inodeIndex de tabla de inodos
     */
    static bool getInode(const std::string& diskPath, const SuperBlock& sb,
                         int inodeIndex, Inode& inode);

    /**
     * Escribe un inodo pos inodeIndex
     */
    static bool writeInode(const std::string& diskPath, const SuperBlock& sb,
                           int inodeIndex, const Inode& inode);

    /**
     * Lee el archivo segun su inodo
     * @return string
     */
    static std::string readFile(const std::string& diskPath, const SuperBlock& sb,
                                int inodeIndex);

    /**
     * Escribe el contenido de archivo en su inodo
     * Asigna nuevos bloques ctualiza el SuperBloque 
     * @return 
     */
    static bool writeFile(const std::string& diskPath, int partStart,
                          int inodeIndex, const std::string& content);

    /**
     * Encuentra el byte de inicio de una partición por nombre buscando en el MBR.
     * @return 
     */
    static int findPartitionStart(const std::string& diskPath, const std::string& partName);

    /**
     * Navega el árbol de directorios 
     * @param diskPath  
     * @param sb        SuperBloque 
     * @param path      
     * @return índice inodo
     */
    static int findInodeByPath(const std::string& diskPath, const SuperBlock& sb,
                               const std::string& path);
};

#endif // EXT2HELPER_H
