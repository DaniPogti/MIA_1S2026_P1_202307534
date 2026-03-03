#include "structures/EBR.h"
#include <cstring>

/**
 * @brief Constructor por defecto del EBR
 * Inicializa el EBR como vacío/no usado
 */
EBR::EBR() {
    part_mount = '0';       // No montada
    part_fit = 'W';         // Worst Fit por defecto
    part_start = -1;        // Sin posición asignada
    part_s = 0;             // Sin tamaño
    part_next = -1;         // No hay siguiente EBR
    
    // Inicializar nombre vacío
    memset(part_name, 0, 16);
}
