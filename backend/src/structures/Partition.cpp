#include "structures/Partition.h"
#include <cstring>

/**
 * @brief Constructor por defecto de Partition
 * Inicializa la partición como vacía/no usada
 */
Partition::Partition() {
    part_status = '0';          // No montada
    part_type = '\0';           // Sin tipo
    part_fit = 'W';             // Worst Fit por defecto (según enunciado)
    part_start = -1;            // Sin posición asignada
    part_s = 0;                 // Sin tamaño
    part_correlative = -1;      // Sin correlativo
    
    // Inicializar nombre vacío
    memset(part_name, 0, 16);
    
    // Inicializar ID vacío
    memset(part_id, 0, 4);
}
