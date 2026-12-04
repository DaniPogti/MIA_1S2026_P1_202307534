#include "structures/MBR.h"
#include <cstring>

MBR::MBR() {
    mbr_tamano = 0;
    mbr_fecha_creacion = 0;
    mbr_dsk_signature = 0;
    dsk_fit = 'F'; // First Fit por defecto
    
    // Inicializar las 4 particiones vacías
    for (int i = 0; i < 4; i++) {
        mbr_partitions[i] = Partition();
    }
}
