#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <string>

/**
 * guarda en RAM la sesión de usuario activa.
 */
class SessionManager {
public:
    static SessionManager& getInstance() {
        static SessionManager instance;
        return instance;
    }

    // No copiar ni mover
    SessionManager(const SessionManager&) = delete;
    SessionManager& operator=(const SessionManager&) = delete;

    /** true si hay usuario */
    bool isLoggedIn() const { return loggedIn_; }

    /** true si usuario es root */
    bool isRoot() const { return loggedIn_ && currentUser_ == "root"; }

    /** Nombre del usuario */
    const std::string& getUser() const { return currentUser_; }

    /** ID de la partición montada */
    const std::string& getPartId() const { return currentPartId_; }

    /** Ruta disco */
    const std::string& getDiskPath() const { return currentDiskPath_; }

    /** Nombre partición activa */
    const std::string& getPartName() const { return currentPartName_; }

    /** Byte de inicio */
    int getPartStart() const { return currentPartStart_; }

    /**
     * Abre sesión.
     * @param user       Nombre 
     * @param partId     
     * @param diskPath   
     * @param partName   
     * @param partStart  Byte de inicio de la partición
     */
    void doLogin(const std::string& user, const std::string& partId,
                 const std::string& diskPath, const std::string& partName,
                 int partStart) {
        loggedIn_        = true;
        currentUser_     = user;
        currentPartId_   = partId;
        currentDiskPath_ = diskPath;
        currentPartName_ = partName;
        currentPartStart_= partStart;
    }

    /** Cierra la sesión */
    void doLogout() {
        loggedIn_         = false;
        currentUser_      = "";
        currentPartId_    = "";
        currentDiskPath_  = "";
        currentPartName_  = "";
        currentPartStart_ = -1;
    }

private:
    SessionManager() {}

    bool        loggedIn_         = false;
    std::string currentUser_;
    std::string currentPartId_;
    std::string currentDiskPath_;
    std::string currentPartName_;
    int         currentPartStart_ = -1;
};

#endif // SESSION_MANAGER_H
