#include "commands/LogoutCommand.h"
#include "utils/Logger.h"
#include "utils/SessionManager.h"

void LogoutCommand::execute() {
    Logger::info("=== Ejecutando comando LOGOUT ===");

    if (!SessionManager::getInstance().isLoggedIn()) {
        Logger::error("LOGOUT: no hay ninguna sesion activa");
        return;
    }

    std::string user = SessionManager::getInstance().getUser();
    SessionManager::getInstance().doLogout();
    Logger::success("Sesion cerrada correctamente para el usuario '" + user + "'");
}
