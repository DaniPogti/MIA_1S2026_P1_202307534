#ifndef MOUNTMANAGER_H
#define MOUNTMANAGER_H

#include <string>
#include <map>
#include <vector>

/**
 * @brief Estructura que representa una partición montada en memoria RAM
 */
struct MountedPartition {
    std::string id;     // ID generado: ej. "341A"
    std::string path;  
    std::string name;   
};

/**
 * @brief 
 */
class MountManager {
public:
    /**
     * @brief Obtiene la instancia 
     */
    static MountManager& getInstance();

    /**
     * @brief Genera el siguiente ID 
     * @param diskPath 
     * @return id generado 
     */
    std::string generateId(const std::string& diskPath);

    /**
     * @brief Registra una partición 
     * @param id      
     * @param diskPath 
     * @param name    
     */
    void registerMount(const std::string& id,
                       const std::string& diskPath,
                       const std::string& name);

    /**
     * @brief 
     * @param diskPath 
     * @param name    
     */
    bool isMounted(const std::string& diskPath,
                   const std::string& name) const;

    /**
     * @brief Busca información de un montaje por ID
     * @param id     
     * @param result 
     * @return 
     */
    bool getById(const std::string& id, MountedPartition& result) const;

    /**
     * @brief 
     */
    const std::vector<MountedPartition>& getAll() const;

    /**
     * @brief 
     */
    int count() const;

    MountManager(const MountManager&)            = delete;
    MountManager& operator=(const MountManager&) = delete;

private:
    MountManager() = default;

    // Lista de particiones montadas
    std::vector<MountedPartition> mountedList;

    // uta del disco letra asignada 
    std::map<std::string, char> diskToLetter;

    // uta del disco cantidad de particiones montadas de ese disco
    std::map<std::string, int> diskPartCount;

    // Siguiente letra disponible
    char nextLetter = 'A';

    //
    static const std::string CARNET_SUFFIX; // "34"
};

#endif // MOUNTMANAGER_H
