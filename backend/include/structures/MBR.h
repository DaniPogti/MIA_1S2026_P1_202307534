#ifndef MBR_H
#define MBR_H

#include <ctime>
#include "Partition.h"

/**
 * @brief Master Boot Record
 */
struct MBR {
    int mbr_tamano;              // Tamaño total del disco en bytes
    time_t mbr_fecha_creacion;   // Fecha y hora de creación del disco
    int mbr_dsk_signature;       // Número aleatorio único del disco
    char dsk_fit;                // Tipo de ajuste: B (Best), F (First), W (Worst)
    Partition mbr_partitions[4]; // Array de 4 particiones

    /**
     * @brief 
     */
    MBR();
};

#endif // MBR_H
