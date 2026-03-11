#ifndef REPCOMMAND_H
#define REPCOMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief REP reportes
 */

class RepCommand : public Command {
public:
    std::string getName() const override { return "rep"; }
    void execute() override;

private:
    bool validateParameters();

    // tabla MBR con particiones y cadena EBR
    void repMBR(const std::string& diskPath, const std::string& outputPath);

    // barra visual proporcional del disco
    void repDISK(const std::string& diskPath, const std::string& outputPath);

    // SB tabla con todos los campos SuperBloque
    void repSB(const std::string& diskPath, const std::string& partName,
               const std::string& outputPath);

    // Tabla de inodos 
    void repInode(const std::string& diskPath, const std::string& partName,
                  const std::string& outputPath);

    // Tabla de bloques carpeta archivo apuntadores
    void repBlock(const std::string& diskPath, const std::string& partName,
                  const std::string& outputPath);

    // Bitmap de inodos 
    void repBmInode(const std::string& diskPath, const std::string& partName,
                    const std::string& outputPath);

    // Bitmap de bloques 
    void repBmBlock(const std::string& diskPath, const std::string& partName,
                    const std::string& outputPath);

    // Árbol completo EXT2
    void repTree(const std::string& diskPath, const std::string& partName,
                 const std::string& outputPath);

    // Listado de directorio
    void repLs(const std::string& diskPath, const std::string& partName,
               const std::string& outputPath, const std::string& pathFileLs);

    // Contenido de archivo
    void repFile(const std::string& diskPath, const std::string& partName,
                 const std::string& outputPath, const std::string& pathFileLs);

    // Escribe el HTML 
    bool writeReport(const std::string& htmlContent, const std::string& outputPath);

    // time_t a string legible
    std::string timeToString(time_t t);
};

#endif // REPCOMMAND_H
