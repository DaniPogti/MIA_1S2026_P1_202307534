#include "utils/Parser.h"
#include "utils/Logger.h"
#include "utils/FileManager.h"
#include "commands/MkdiskCommand.h"
#include "commands/RmdiskCommand.h"
#include "commands/FdiskCommand.h"
#include "commands/MountCommand.h"
#include "commands/MountedCommand.h"
#include "commands/MkfsCommand.h"
#include "commands/RepCommand.h"
#include "commands/LoginCommand.h"
#include "commands/LogoutCommand.h"
#include "commands/MkgrpCommand.h"
#include "commands/RmgrpCommand.h"
#include "commands/MkusrCommand.h"
#include "commands/RmusrCommand.h"
#include "commands/ChgrpCommand.h"
#include "commands/CatCommand.h"
#include "commands/MkdirCommand.h"
#include "commands/MkfileCommand.h"
#include <iostream>
#include <string>
#include <algorithm>

/**
 * @brief Muestra el banner de bienvenida
 */
void showWelcomeBanner() {
    std::cout << "\n";
    std::cout << "==================================================\n";
    std::cout << "         ExtreamFS - Sistema de Archivos EXT2    \n";
    std::cout << "              Proyecto MIA 1S2026                 \n";
    std::cout << "                Carnet: 202307534                 \n";
    std::cout << "==================================================\n";
    std::cout << "\n";
    std::cout << "Escribe 'help' para ver los comandos disponibles\n";
    std::cout << "Escribe 'exit' o 'quit' para salir\n";
    std::cout << "\n";
}

/**
 * @brief Muestra los comandos disponibles
 */
void showHelp() {
    std::cout << "\n=== COMANDOS DISPONIBLES ===\n\n";
    
    std::cout << "ADMINISTRACIÓN DE DISCOS:\n";
    std::cout << "  mkdisk   - Crear un disco virtual (.mia)\n";
    std::cout << "  rmdisk   - Eliminar un disco virtual\n";
    std::cout << "  fdisk    - Gestionar particiones\n";
    std::cout << "  mount    - Montar una partición\n";
    std::cout << "  mounted  - Mostrar particiones montadas\n";
    std::cout << "\n";
    
    std::cout << "SISTEMA DE ARCHIVOS:\n";
    std::cout << "  mkfs     - Formatear partición (EXT2)\n";
    std::cout << "  login    - Iniciar sesión\n";
    std::cout << "  logout   - Cerrar sesión\n";
    std::cout << "  mkgrp    - Crear grupo\n";
    std::cout << "  rmgrp    - Eliminar grupo\n";
    std::cout << "  mkusr    - Crear usuario\n";
    std::cout << "  rmusr    - Eliminar usuario\n";
    std::cout << "  chgrp    - Cambiar grupo de usuario\n";
    std::cout << "\n";
    
    std::cout << "ARCHIVOS Y CARPETAS:\n";
    std::cout << "  mkfile   - Crear archivo\n";
    std::cout << "  mkdir    - Crear carpeta\n";
    std::cout << "  cat      - Mostrar contenido de archivo\n";
    std::cout << "\n";
    
    std::cout << "REPORTES:\n";
    std::cout << "  rep      - Generar reportes (mbr, disk, tree, etc.)\n";
    std::cout << "\n";
    
    std::cout << "UTILIDADES:\n";
    std::cout << "  help     - Mostrar esta ayuda\n";
    std::cout << "  clear    - Limpiar pantalla\n";
    std::cout << "  exit     - Salir del programa\n";
    std::cout << "\n";
}

/**
 * @brief Verifica si es un comando de salida
 */
bool isExitCommand(const std::string& input) {
    std::string lower = Parser::toLowerCase(Parser::trim(input));
    return (lower == "exit" || lower == "quit" || lower == "salir");
}

/**
 * @brief Verifica si es un comando de ayuda
 */
bool isHelpCommand(const std::string& input) {
    std::string lower = Parser::toLowerCase(Parser::trim(input));
    return (lower == "help" || lower == "ayuda" || lower == "?");
}

/**
 * @brief Verifica si es un comando para limpiar pantalla
 */
bool isClearCommand(const std::string& input) {
    std::string lower = Parser::toLowerCase(Parser::trim(input));
    return (lower == "clear" || lower == "cls");
}

/**
 * @brief Ejecuta el comando parseado
 */
void executeCommand(const std::string& cmd) {
    // Comandos de administración de discos
    if (cmd == "mkdisk") {
        MkdiskCommand mkdisk;
        mkdisk.setParameters(Parser::getParameters());
        mkdisk.execute();
        
    } else if (cmd == "rmdisk") {
        RmdiskCommand rmdisk;
        rmdisk.setParameters(Parser::getParameters());
        rmdisk.execute();
        
    } else if (cmd == "fdisk") {
        FdiskCommand fdisk;
        fdisk.setParameters(Parser::getParameters());
        fdisk.execute();
        
    } else if (cmd == "mount") {
        MountCommand mount;
        mount.setParameters(Parser::getParameters());
        mount.execute();
        
    } else if (cmd == "mounted") {
        MountedCommand mounted;
        mounted.execute();
        
    // Comandos del sistema de archivos
    } else if (cmd == "mkfs") {
        MkfsCommand mkfs;
        mkfs.setParameters(Parser::getParameters());
        mkfs.execute();
        
    } else if (cmd == "login") {
        LoginCommand login;
        login.setParameters(Parser::getParameters());
        login.execute();

    } else if (cmd == "logout") {
        LogoutCommand logout;
        logout.execute();

    } else if (cmd == "mkgrp") {
        MkgrpCommand mkgrp;
        mkgrp.setParameters(Parser::getParameters());
        mkgrp.execute();

    } else if (cmd == "rmgrp") {
        RmgrpCommand rmgrp;
        rmgrp.setParameters(Parser::getParameters());
        rmgrp.execute();

    } else if (cmd == "mkusr") {
        MkusrCommand mkusr;
        mkusr.setParameters(Parser::getParameters());
        mkusr.execute();

    } else if (cmd == "rmusr") {
        RmusrCommand rmusr;
        rmusr.setParameters(Parser::getParameters());
        rmusr.execute();

    } else if (cmd == "chgrp") {
        ChgrpCommand chgrp;
        chgrp.setParameters(Parser::getParameters());
        chgrp.execute();
        
    // Comandos de archivos y carpetas
    } else if (cmd == "mkfile") {
        MkfileCommand mkfile;
        mkfile.setParameters(Parser::getParameters());
        mkfile.execute();
        
    } else if (cmd == "mkdir") {
        MkdirCommand mkdir_cmd;
        mkdir_cmd.setParameters(Parser::getParameters());
        mkdir_cmd.execute();
        
    } else if (cmd == "cat") {
        CatCommand cat;
        cat.setParameters(Parser::getParameters());
        cat.execute();
        
    // Comandos de reportes
    } else if (cmd == "rep") {
        RepCommand rep;
        rep.setParameters(Parser::getParameters());
        rep.execute();
        
    } else {
        Logger::error("Comando no reconocido: '" + cmd + "'");
        Logger::info("Escribe 'help' para ver los comandos disponibles");
    }
}

/**
 * @brief Procesa una línea de comando
 */
void processLine(const std::string& input) {
    // Verificar si es un comentario
    std::string trimmed = Parser::trim(input);
    if (trimmed.empty()) {
        return; // Línea vacía
    }
    
    if (trimmed[0] == '#') {
        // Es un comentario, mostrarlo
        std::cout << trimmed << std::endl;
        return;
    }
    
    // Parsear el comando
    if (Parser::parse(input)) {
        std::string cmd = Parser::getCommand();
        
        if (!cmd.empty()) {
            // Ejecutar el comando
            executeCommand(cmd);
        }
    } else {
        // Error al parsear
        if (!trimmed.empty()) {
            Logger::error("Error al parsear el comando");
        }
    }
}

/**
 * @brief Función principal
 */
int main(int argc, char* argv[]) {
    // Deshabilitar buffering de stdout (necesario cuando stdout es un pipe)
    std::cout << std::unitbuf;

    // Mostrar banner de bienvenida
    showWelcomeBanner();
    
    // Habilitar modo debug si se pasa como argumento
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "-debug" || arg == "--debug") {
            Logger::setDebugMode(true);
            Logger::debug("Modo debug habilitado");
        }
    }
    
    // Loop principal
    std::string input;
    bool running = true;
    
    while (running) {
        // Mostrar prompt
        std::cout << "> ";
        
        // Leer línea completa
        if (!std::getline(std::cin, input)) {
            // EOF o error en la entrada
            break;
        }
        
        // Verificar comandos especiales
        // Marcador especial usado por el servidor Node para delimitar batches
        if (Parser::trim(input) == "__end__") {
            std::cout << "===EXTREAMFS_END===" << std::endl;
            continue;
        }

        if (isExitCommand(input)) {
            Logger::info("Saliendo del sistema...");
            std::cout << "\nHasta pronto!\n" << std::endl;
            running = false;
            continue;
        }
        
        if (isHelpCommand(input)) {
            showHelp();
            continue;
        }
        
        if (isClearCommand(input)) {
            // Limpiar pantalla (funciona en Linux/Mac)
            std::cout << "\033[2J\033[1;1H";
            showWelcomeBanner();
            continue;
        }
        
        // Procesar la línea de comando
        processLine(input);
        std::cout << std::endl;
    }
    
    return 0;
}
