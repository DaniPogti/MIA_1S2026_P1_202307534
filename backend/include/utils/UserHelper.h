#ifndef USER_HELPER_H
#define USER_HELPER_H

#include <string>
#include <vector>

/**
 * Entrada del archivo users.txt.
 * Formato de línea:
 *   Grupo  → uid,G,nombre
 *   Usuario→ uid,U,nombre,grupo,password
 *
 * uid == 0 significa que la entrada fue eliminada (pero la línea se conserva).
 */
struct UserEntry {
    int         uid  = 0;
    char        type = 0;       // 'G' o 'U'
    std::string name;
    std::string grp;            // Solo para 'U'
    std::string pass;           // Solo para 'U'
    bool        empty = false;  // Línea en blanco (ignorar)
};

class UserHelper {
public:
    /** Parsea el contenido completo de users.txt en una lista de entradas */
    static std::vector<UserEntry> parse(const std::string& content);

    /** Serializa la lista de entradas de vuelta a texto */
    static std::string serialize(const std::vector<UserEntry>& entries);

    /** Devuelve el mayor uid encontrado en las entradas */
    static int maxUid(const std::vector<UserEntry>& entries);

    /** Busca un grupo por nombre (uid != 0). Retorna nullptr si no existe. */
    static const UserEntry* findGroup(const std::vector<UserEntry>& entries,
                                      const std::string& name);

    /** Busca un usuario por nombre (uid != 0). Retorna nullptr si no existe. */
    static const UserEntry* findUser(const std::vector<UserEntry>& entries,
                                     const std::string& name);
};

#endif // USER_HELPER_H
