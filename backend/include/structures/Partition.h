#ifndef PARTITION_H
#define PARTITION_H

/**
 * @brief Estructura de Partición
 * Representa una partición dentro del MBR.
 * Puede ser de tipo Primaria (P) o Extendida (E).
 */
struct Partition {
    char part_status;       // Estado: '0' = No montada, '1' = Montada
    char part_type;         // Tipo: 'P' = Primaria, 'E' = Extendida
    char part_fit;          // Ajuste: 'B' = Best, 'F' = First, 'W' = Worst
    int part_start;         // Byte donde inicia la partición
    int part_s;             // Tamaño total de la partición en bytes
    char part_name[16];     // Nombre de la partición
    int part_correlative;   // Correlativo de partición (-1 si no está montada)
    char part_id[4];        // ID de partición (ej: 341A)

    /**
     * @brief Constructor por defecto
     * Inicializa la partición vacía
     */
    Partition();
};

#endif // PARTITION_H
