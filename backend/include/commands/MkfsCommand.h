#ifndef MKFS_COMMAND_H
#define MKFS_COMMAND_H

#include "Command.h"

/**
 * @brief Comando MKFS
 * Formatea una partición montada con el sistema de archivos EXT2.
 * Crea el SuperBloque, bitmaps, tabla de inodos, tabla de bloques
 * y la estructura raíz con el archivo users.txt inicial.
 *
 * Parámetros:
 *   -id    (obligatorio) ID de la partición montada (ej: "341A")
 *   -type  (opcional)    Tipo de formateo: "full" (por defecto)
 *
 * Uso:
 *   mkfs -id=341A
 *   mkfs -type=full -id=341A
 */
class MkfsCommand : public Command {
public:
    MkfsCommand() {}
    ~MkfsCommand() {}

    std::string getName() const override {
        return "mkfs";
    }

    void execute() override;

private:
    /**
     * @brief Valida los parámetros requeridos
     * @return true si son válidos
     */
    bool validateParameters();
};

#endif // MKFS_COMMAND_H
