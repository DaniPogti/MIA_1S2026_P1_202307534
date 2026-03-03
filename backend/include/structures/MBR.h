#ifndef MBR_H
#define MBR_H

#include <ctime>
#include "Partition.h"

/**
 * @brief Master Boot Record (MBR)
 * Estructura que contiene la información del disco y sus particiones.
 * Se escribe en el primer sector del disco.
 */
struct MBR {
    int mbr_tamano;              // Tamaño total del disco en bytes
    time_t mbr_fecha_creacion;   // Fecha y hora de creación del disco
    int mbr_dsk_signature;       // Número aleatorio único del disco
    char dsk_fit;                // Tipo de ajuste: B (Best), F (First), W (Worst)
    Partition mbr_partitions[4]; // Array de 4 particiones

    /**
     * @brief Constructor por defecto
     * Inicializa el MBR con valores por defecto
     */
    MBR();
};

#endif // MBR_H
