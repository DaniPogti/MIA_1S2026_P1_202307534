#ifndef EBR_H
#define EBR_H

/**
 * @brief Extended Boot Record (EBR)
 * Descriptor de una unidad lógica dentro de una partición extendida.
 * Funciona como una lista enlazada de particiones lógicas.
 */
struct EBR {
    char part_mount;        // Estado: '0' = No montada, '1' = Montada
    char part_fit;          // Ajuste: 'B' = Best, 'F' = First, 'W' = Worst
    int part_start;         // Byte donde inicia la partición lógica
    int part_s;             // Tamaño total de la partición en bytes
    int part_next;          // Byte del próximo EBR (-1 si no hay siguiente)
    char part_name[16];     // Nombre de la partición lógica

    /**
     * @brief Constructor por defecto
     * Inicializa el EBR vacío
     */
    EBR();
};

#endif // EBR_H
