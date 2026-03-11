#include "commands/RepCommand.h"
#include "utils/Logger.h"
#include "utils/MountManager.h"
#include "utils/EXT2Helper.h"
#include "utils/UserHelper.h"
#include "structures/MBR.h"
#include "structures/Partition.h"
#include "structures/EBR.h"
#include "structures/SuperBlock.h"
#include "structures/Inode.h"
#include "structures/Block.h"
#include <map>
#include <vector>
#include <set>
#include <functional>

#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstring>
#include <cmath>
#include <sys/stat.h>
#include <sys/types.h>
#include <libgen.h>
#include <string.h>
#include <algorithm>


std::string RepCommand::timeToString(time_t t) {
    if (t <= 0) return "N/A";
    struct tm* tm_info = localtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);
    return std::string(buf);
}

// directorios padre 
static void mkdirRecursive(const std::string& filePath) {
    std::string dir = filePath;
    // Obtener directorio padre
    size_t pos = dir.find_last_of('/');
    if (pos == std::string::npos) return;
    dir = dir.substr(0, pos);
    if (dir.empty()) return;

    // Crear cada nivel
    std::string current;
    std::istringstream ss(dir);
    std::string token;
    if (dir[0] == '/') current = "/";
    std::string remaining = dir;
    size_t start = (dir[0] == '/') ? 1 : 0;
    while (start < remaining.size()) {
        size_t slash = remaining.find('/', start);
        std::string part = (slash == std::string::npos)
                           ? remaining.substr(start)
                           : remaining.substr(start, slash - start);
        current += part + "/";
        mkdir(current.c_str(), 0755);
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
}

bool RepCommand::writeReport(const std::string& htmlContent,
                             const std::string& outputPath) {
    
    std::string finalPath = outputPath;
    size_t dotPos = outputPath.find_last_of('.');
    size_t slashPos = outputPath.find_last_of('/');
    bool hasDot = (dotPos != std::string::npos &&
                   (slashPos == std::string::npos || dotPos > slashPos));
    if (hasDot) {
        std::string ext = outputPath.substr(dotPos);
        if (ext != ".html") {
            finalPath = outputPath.substr(0, dotPos) + ".html";
            Logger::warning("Extension cambiada a .html -> " + finalPath);
        }
    } else {
        finalPath = outputPath + ".html";
    }

    mkdirRecursive(finalPath);
    std::ofstream out(finalPath);
    if (!out.is_open()) {
        Logger::error("No se pudo crear el archivo: " + finalPath);
        return false;
    }
    out << htmlContent;
    out.close();
    Logger::success("Reporte generado en: " + finalPath);
    Logger::info("Abre el archivo en navegador");
    return true;
}

// CSS base compartido por todos los reportes
static std::string htmlBase(const std::string& title, const std::string& extraCss = "") {
    return R"(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<title>)" + title + R"(</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { background: #f0f0f0; font-family: Arial, sans-serif;
         display: flex; justify-content: center; padding: 30px 20px; }
  .report-wrap { width: 100%; max-width: 700px; }
  /* ── SB / MBR shared table ── */
  .rep-table { width: 100%; border-collapse: collapse; font-size: 13px; }
  .rep-table td { padding: 5px 10px; border: 1px solid #bbb; }
  .rep-table .field { font-weight: bold; }
  /* ── SB green theme ── */
  .sb-header { background: #2e7d32; color: #fff; text-align: center;
               font-size: 15px; font-weight: bold; padding: 8px; }
  .sb-footer { background: #2e7d32; color: #fff; text-align: center;
               font-size: 13px; padding: 5px; }
  .rep-table.sb tr:nth-child(odd)  td { background: #a5d6a7; }
  .rep-table.sb tr:nth-child(even) td { background: #ffffff; }
  /* ── MBR purple/pink theme ── */
  .sec-primary { background: #9575cd; color: #fff; font-weight: bold;
                 padding: 5px 10px; text-align: center; font-size: 13px; }
  .sec-logical { background: #ef9a9a; color: #fff; font-weight: bold;
                 padding: 5px 10px; text-align: center; font-size: 13px; }
  .sec-extended{ background: #ffb74d; color: #fff; font-weight: bold;
                 padding: 5px 10px; text-align: center; font-size: 13px; }
  .rep-table.mbr tr:nth-child(odd)  td { background: #ede7f6; }
  .rep-table.mbr tr:nth-child(even) td { background: #ffffff; }
  .rep-table.mbr-log tr:nth-child(odd)  td { background: #fce4ec; }
  .rep-table.mbr-log tr:nth-child(even) td { background: #ffffff; }
  .mbr-title { background: #7e57c2; color: #fff; text-align: center;
               font-size: 16px; font-weight: bold; padding: 10px;
               letter-spacing: 1px; margin-bottom: 2px; }
  /* ── DISK diagram ── */
  .disk-diagram { display: flex; border: 2px solid #555; height: 80px;
                  width: 100%; overflow: hidden; margin: 16px 0 8px; }
  .disk-seg { display: flex; flex-direction: column; align-items: center;
              justify-content: center; border-right: 1px solid #555;
              font-size: 11px; text-align: center; overflow: hidden;
              padding: 2px; line-height: 1.3; color: #fff; font-weight: bold; }
  .disk-seg:last-child { border-right: none; }
  /* Segment colors */
  .disk-seg-mbr  { background: #616161; }
  .disk-seg-prim { background: #1565c0; }
  .disk-seg-free { background: #bdbdbd; color: #555; font-weight: normal; }
  /* Extended outer segment */
  .disk-seg-ext  { background: #e65100; flex-direction: column; align-items: stretch;
                   justify-content: flex-start; padding: 3px 2px; }
  /* Logical inside extended */
  .disk-seg-log  { background: #2e7d32; border-right: 1px solid #aaa; }
  /* Legend */
  .disk-legend { display: flex; gap: 16px; flex-wrap: wrap;
                 margin: 8px 0 16px; font-size: 12px; }
  .leg-item { display: flex; align-items: center; gap: 5px; }
  .leg-dot  { width: 14px; height: 14px; border-radius: 2px; display: inline-block; }
  /* Detail table (disk/mbr) */
  .rep-table th  { background: #546e7a; color: #fff; padding: 5px 8px; border: 1px solid #90a4ae; }
  .rep-table tr:nth-child(even) td { background: #eceff1; }
  .rep-table td  { padding: 4px 8px; border: 1px solid #ccc; }
)" + extraCss + R"(
</style>
</head>
<body>
<div class="report-wrap">
)";
}

static std::string htmlFooter() {
    return "</div>\n</body>\n</html>";
}

bool RepCommand::validateParameters() {
    if (!rejectUnknownParameters({"id", "path", "name", "path_file_ls"})) {
        return false;
    }
    if (parameters.find("id") == parameters.end()) {
        Logger::error("REP: falta parámetro obligatorio -id");
        return false;
    }
    if (parameters.find("path") == parameters.end()) {
        Logger::error("REP: falta parámetro obligatorio -path");
        return false;
    }
    if (parameters.find("name") == parameters.end()) {
        Logger::error("REP: falta parámetro obligatorio -name");
        return false;
    }
    std::string name = parameters["name"];
    static const std::vector<std::string> valid = {
        "mbr","disk","inode","block","bm_inode","bm_block","tree","sb","file","ls"
    };
    if (std::find(valid.begin(), valid.end(), name) == valid.end()) {
        Logger::error("REP: valor inválido para -name: '" + name +
                      "'. Valores válidos: mbr, disk, inode, block, bm_inode, bm_block, tree, sb, file, ls");
        return false;
    }
    return true;
}


void RepCommand::execute() {
    if (!validateParameters()) return;

    std::string id         = parameters["id"];
    std::string outputPath = parameters["path"];
    std::string name       = parameters["name"];

    // Buscar la partición montada por ID
    MountedPartition mp;
    if (!MountManager::getInstance().getById(id, mp)) {
        Logger::error("REP: no existe ninguna partición montada con id '" + id + "'");
        return;
    }

    Logger::info("REP: generando reporte '" + name + "' para id=" + id +
                 " disco=" + mp.path);

    if (name == "mbr") {
        repMBR(mp.path, outputPath);
    } else if (name == "disk") {
        repDISK(mp.path, outputPath);
    } else if (name == "sb") {
        repSB(mp.path, mp.name, outputPath);
    } else if (name == "inode") {
        repInode(mp.path, mp.name, outputPath);
    } else if (name == "block") {
        repBlock(mp.path, mp.name, outputPath);
    } else if (name == "bm_inode") {
        repBmInode(mp.path, mp.name, outputPath);
    } else if (name == "bm_block") {
        repBmBlock(mp.path, mp.name, outputPath);
    } else if (name == "tree") {
        repTree(mp.path, mp.name, outputPath);
    } else if (name == "ls") {
        std::string pfls = parameters.count("path_file_ls") ? parameters["path_file_ls"] : "/";
        repLs(mp.path, mp.name, outputPath, pfls);
    } else if (name == "file") {
        std::string pfls = parameters.count("path_file_ls") ? parameters["path_file_ls"] : "";
        if (pfls.empty()) {
            Logger::error("REP FILE: se requiere el parámetro -path_file_ls");
            return;
        }
        repFile(mp.path, mp.name, outputPath, pfls);
    } else {
        Logger::warning("REP: reporte '" + name + "' aún no implementado.");
    }
}


void RepCommand::repMBR(const std::string& diskPath,
                        const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP MBR: no se puede abrir el disco: " + diskPath);
        return;
    }
    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    if (!disk) {
        Logger::error("REP MBR: error al leer el MBR");
        disk.close();
        return;
    }

    std::ostringstream html;
    html << htmlBase("Reporte MBR");

    // Título principal
    html << "<div class='mbr-title'>REPORTE DE MBR</div>\n";

    // Tabla campos del MBR 
    html << "<table class='rep-table mbr'>\n";
    html << "<tr><td class='field'>mbr_tamano</td><td>" << mbr.mbr_tamano << "</td></tr>\n";
    html << "<tr><td class='field'>mbr_fecha_creacion</td><td>" << timeToString(mbr.mbr_fecha_creacion) << "</td></tr>\n";
    html << "<tr><td class='field'>mbr_dsk_signature</td><td>" << mbr.mbr_dsk_signature << "</td></tr>\n";
    char dskFit[2] = { mbr.dsk_fit, '\0' };
    html << "<tr><td class='field'>dsk_fit</td><td>" << dskFit << "</td></tr>\n";
    html << "</table>\n";

    // Una sección por cada partición 
    for (int i = 0; i < 4; i++) {
        Partition& p = mbr.mbr_partitions[i];
        bool isEmpty = (p.part_start <= 0 && p.part_s <= 0);
        if (isEmpty) continue;

        char nameBuf[17] = {0};
        strncpy(nameBuf, p.part_name, 16);
        char idBuf[5]  = {0};
        strncpy(idBuf, p.part_id, 4);
        char fitBuf[2] = { p.part_fit, '\0' };
        char typeBuf[2]= { p.part_type, '\0' };

        // Cabecera de sección según tipo
        if (p.part_type == 'E') {
            html << "<div class='sec-extended'>Particion Extendida</div>\n";
        } else {
            html << "<div class='sec-primary'>Particion</div>\n";
        }

        std::string tableClass = (p.part_type == 'E') ? "rep-table mbr" : "rep-table mbr";
        html << "<table class='" << tableClass << "'>\n";
        html << "<tr><td class='field'>part_status</td><td>" << (p.part_status == '1' ? "1" : "0") << "</td></tr>\n";
        html << "<tr><td class='field'>part_type</td><td>" << typeBuf << "</td></tr>\n";
        html << "<tr><td class='field'>part_fit</td><td>" << fitBuf << "</td></tr>\n";
        html << "<tr><td class='field'>part_start</td><td>" << p.part_start << "</td></tr>\n";
        html << "<tr><td class='field'>part_s</td><td>" << p.part_s << "</td></tr>\n";
        html << "<tr><td class='field'>part_name</td><td>" << nameBuf << "</td></tr>\n";
        html << "<tr><td class='field'>part_correlative</td><td>" << p.part_correlative << "</td></tr>\n";
        html << "<tr><td class='field'>part_id</td><td>" << (idBuf[0] ? idBuf : "N/A") << "</td></tr>\n";
        html << "</table>\n";

        // Si es extendida, recorrer cadena EBR
        if (p.part_type == 'E' && p.part_start > 0) {
            int ebrOffset = p.part_start;
            int ebrCount  = 0;
            while (ebrOffset != -1 && ebrCount < 100) {
                disk.seekg(ebrOffset, std::ios::beg);
                EBR ebr;
                disk.read(reinterpret_cast<char*>(&ebr), sizeof(EBR));
                if (!disk) break;

                char ebrName[17] = {0};
                strncpy(ebrName, ebr.part_name, 16);
                char ebrFit[2] = { ebr.part_fit, '\0' };

                html << "<div class='sec-logical'>Particion Logica</div>\n";
                html << "<table class='rep-table mbr-log'>\n";
                html << "<tr><td class='field'>part_status</td><td>" << (ebr.part_mount == '1' ? "1" : "0") << "</td></tr>\n";
                html << "<tr><td class='field'>part_next</td><td>" << ebr.part_next << "</td></tr>\n";
                html << "<tr><td class='field'>part_fit</td><td>" << ebrFit << "</td></tr>\n";
                html << "<tr><td class='field'>part_start</td><td>" << ebr.part_start << "</td></tr>\n";
                html << "<tr><td class='field'>part_size</td><td>" << ebr.part_s << "</td></tr>\n";
                html << "<tr><td class='field'>part_name</td><td>" << ebrName << "</td></tr>\n";
                html << "</table>\n";

                ebrOffset = ebr.part_next;
                ebrCount++;
            }
        }
    }

    html << "<div style='text-align:center;background:#7e57c2;color:#fff;"
         << "font-size:12px;padding:4px;margin-top:2px;'>Reporte de MBR</div>\n";
    html << htmlFooter();
    disk.close();
    writeReport(html.str(), outputPath);
}


void RepCommand::repDISK(const std::string& diskPath,
                         const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP DISK: no se puede abrir el disco: " + diskPath);
        return;
    }
    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));

    struct PartInfo { int start, size; char type; char name[17]; };
    std::vector<PartInfo> parts;
    double usedByParts = 0;

    for (int i = 0; i < 4; i++) {
        Partition& p = mbr.mbr_partitions[i];
        if (p.part_start > 0 && p.part_s > 0) {
            PartInfo pi; pi.start=p.part_start; pi.size=p.part_s; pi.type=p.part_type;
            memset(pi.name,0,17); strncpy(pi.name,p.part_name,16);
            parts.push_back(pi); usedByParts+=p.part_s;
        }
    }
    std::sort(parts.begin(),parts.end(),[](const PartInfo& a,const PartInfo& b){return a.start<b.start;});

    double totalSize = (double)mbr.mbr_tamano;
    double mbrSize   = (double)sizeof(MBR);
    double freeSpace = totalSize - mbrSize - usedByParts;
    if (freeSpace < 0) freeSpace = 0;

    std::ostringstream html;
    html << htmlBase("Reporte DISK");

    html << "<div class='mbr-title'>REPORTE DE DISCO</div>\n";

    // Diagrama proporcional
    html << "<div class='disk-diagram'>\n";

    // MBR
    double mbrPct = (mbrSize / totalSize) * 100.0;
    html << "<div class='disk-seg disk-seg-mbr' style='width:"
         << std::fixed << std::setprecision(2) << mbrPct << "%;'>"
         << "<span>MBR</span><span style='font-size:9px'>"
         << std::fixed << std::setprecision(1) << mbrPct << "%</span></div>\n";

    for (auto& pi : parts) {
        double pct = ((double)pi.size / totalSize) * 100.0;

        if (pi.type == 'E') {
            // Contenedor extendido — leer EBRs para anidar lógicas
            html << "<div class='disk-seg disk-seg-ext' style='width:"
                 << std::fixed << std::setprecision(2) << pct << "%;'>\n";
            html << "<div style='font-size:10px;font-weight:bold;color:#fff;'>"
                 << pi.name << " (E)</div>\n";
            html << "<div style='display:flex;height:40px;margin-top:4px;'>\n";

            double extTotal = (double)pi.size;
            double logUsed  = 0;
            int ebrOff = pi.start;
            int guard  = 0;
            while (ebrOff != -1 && guard++ < 100) {
                disk.seekg(ebrOff, std::ios::beg);
                EBR ebr; disk.read(reinterpret_cast<char*>(&ebr), sizeof(EBR));
                if (!disk) break;
                char en[17]={0}; strncpy(en,ebr.part_name,16);
                double lp = (ebr.part_s > 0) ? ((double)ebr.part_s / extTotal) * 100.0 : 0;
                if (lp > 0) {
                    html << "<div class='disk-seg disk-seg-log' style='width:"
                         << std::fixed << std::setprecision(2) << lp << "%;height:100%;font-size:9px;'>"
                         << en << "</div>\n";
                    logUsed += (double)ebr.part_s;
                }
                ebrOff = ebr.part_next;
            }
            // Libre dentro de extendida
            double freeExt = extTotal - logUsed;
            if (freeExt > 0) {
                double fp = (freeExt / extTotal) * 100.0;
                html << "<div class='disk-seg disk-seg-free' style='width:"
                     << std::fixed << std::setprecision(2) << fp << "%;height:100%;font-size:9px;'>Libre</div>\n";
            }
            html << "</div>\n</div>\n";
        } else {
            html << "<div class='disk-seg disk-seg-prim' style='width:"
                 << std::fixed << std::setprecision(2) << pct << "%;'>"
                 << "<span>" << pi.name << " (P)</span>"
                 << "<span style='font-size:9px'>" << std::fixed << std::setprecision(1) << pct << "%</span>"
                 << "</div>\n";
        }
    }

    if (freeSpace > 0) {
        double freePct = (freeSpace / totalSize) * 100.0;
        html << "<div class='disk-seg disk-seg-free' style='width:"
             << std::fixed << std::setprecision(2) << freePct << "%;'>"
             << "<span>Libre</span><span style='font-size:9px'>"
             << std::fixed << std::setprecision(1) << freePct << "%</span></div>\n";
    }
    html << "</div>\n"; // disk-diagram

    //Leyenda
    html << "<div class='disk-legend'>\n";
    html << "<span class='leg-item'><span class='leg-dot' style='background:#616161'></span>MBR</span>\n";
    html << "<span class='leg-item'><span class='leg-dot' style='background:#1565c0'></span>Primaria</span>\n";
    html << "<span class='leg-item'><span class='leg-dot' style='background:#e65100'></span>Extendida</span>\n";
    html << "<span class='leg-item'><span class='leg-dot' style='background:#2e7d32'></span>Logica</span>\n";
    html << "<span class='leg-item'><span class='leg-dot' style='background:#ccc'></span>Libre</span>\n";
    html << "</div>\n";

    // Tabla detalle
    html << "<table class='rep-table'>\n";
    html << "<tr><th>#</th><th>Nombre</th><th>Tipo</th><th>Inicio</th><th>Tamano (bytes)</th><th>%</th></tr>\n";

    double mp = (mbrSize / totalSize) * 100.0;
    html << "<tr><td>0</td><td>MBR</td><td>-</td><td>0</td>"
         << "<td>" << (int)mbrSize << "</td>"
         << "<td>" << std::fixed << std::setprecision(2) << mp << "%</td></tr>\n";

    int idx=1;
    for(auto& pi:parts){
        double pct=((double)pi.size/totalSize)*100.0;
        std::string tl=(pi.type=='P')?"Primaria":(pi.type=='E')?"Extendida":"Logica";
        html << "<tr><td>"<<idx<<"</td><td>"<<pi.name<<"</td><td>"<<tl<<"</td>"
             << "<td>"<<pi.start<<"</td><td>"<<pi.size<<"</td>"
             << "<td>"<<std::fixed<<std::setprecision(2)<<pct<<"%</td></tr>\n";
        idx++;
    }
    if(freeSpace>0){
        double fp=(freeSpace/totalSize)*100.0;
        html<<"<tr><td>-</td><td>Libre</td><td>-</td><td>-</td>"
            <<"<td>"<<(int)freeSpace<<"</td>"
            <<"<td>"<<std::fixed<<std::setprecision(2)<<fp<<"%</td></tr>\n";
    }
    html << "</table>\n";

    html << "<div style='text-align:center;background:#1565c0;color:#fff;"
         << "font-size:12px;padding:4px;margin-top:2px;'>Reporte de Disco</div>\n";
    html << htmlFooter();
    disk.close();
    writeReport(html.str(), outputPath);
}

//  repSB

void RepCommand::repSB(const std::string& diskPath,
                       const std::string& partName,
                       const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP SB: no se puede abrir el disco: " + diskPath);
        return;
    }

    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));

    int partStart = -1;
    for (int i = 0; i < 4; i++) {
        char nameBuf[17]={0};
        strncpy(nameBuf, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(nameBuf)==partName && mbr.mbr_partitions[i].part_start>0) {
            partStart = mbr.mbr_partitions[i].part_start;
            break;
        }
    }

    if (partStart == -1) {
        Logger::error("REP SB: particion '" + partName + "' no encontrada");
        disk.close(); return;
    }

    disk.seekg(partStart, std::ios::beg);
    SuperBlock sb;
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    disk.close();

    if (sb.s_magic != 0xEF53) {
        Logger::error("REP SB: magic invalido en particion '" + partName + "'");
        Logger::warning("REP SB: ejecuta mkfs primero");
        return;
    }

    std::ostringstream html;
    html << htmlBase("Reporte SuperBloque - " + partName);

    // Cabecera SB
    html << "<table class='rep-table sb'>\n";
    html << "<tr class='sb-header'><th colspan='2'>Super Bloque</th></tr>\n";

    auto row=[&](const std::string& f, const std::string& v){
        html << "<tr><td class='field'>" << f << "</td>"
             << "<td>" << v << "</td></tr>\n";
    };

    row("s_filesystem_type", std::to_string(sb.s_filesystem_type));
    row("s_inodes_count",    std::to_string(sb.s_inodes_count));
    row("s_blocks_count",    std::to_string(sb.s_blocks_count));
    row("s_free_blocks_count", std::to_string(sb.s_free_blocks_count));
    row("s_free_inodes_count", std::to_string(sb.s_free_inodes_count));
    row("s_mtime",   timeToString(sb.s_mtime));
    row("s_umtime",  timeToString(sb.s_umtime));
    row("s_mnt_count", std::to_string(sb.s_mnt_count));

    std::ostringstream ms; ms << "0x" << std::uppercase << std::hex << sb.s_magic;
    row("s_magic",        ms.str());
    row("s_inode_s",      std::to_string(sb.s_inode_s));
    row("s_block_s",      std::to_string(sb.s_block_s));
    row("s_firts_ino",    std::to_string(sb.s_firts_ino));
    row("s_first_blo",    std::to_string(sb.s_first_blo));
    row("s_bm_inode_start", std::to_string(sb.s_bm_inode_start));
    row("s_bm_block_start", std::to_string(sb.s_bm_block_start));
    row("s_inode_start",  std::to_string(sb.s_inode_start));
    row("s_block_start",  std::to_string(sb.s_block_start));

    html << "<tr class='sb-footer'><td colspan='2'>Sistema de Archivos EXT2</td></tr>\n";
    html << "</table>\n";

    // Tabla de uso
    if (sb.s_inodes_count > 0) {
        int ui = sb.s_inodes_count - sb.s_free_inodes_count;
        int ub = sb.s_blocks_count - sb.s_free_blocks_count;
        html << "<table class='rep-table sb' style='margin-top:16px'>\n";
        html << "<tr class='sb-header'><th>Recurso</th><th>Usados</th><th>Libres</th><th>Total</th></tr>\n";
        html << "<tr><td class='field'>Inodos</td><td>"<<ui<<"</td><td>"<<sb.s_free_inodes_count<<"</td><td>"<<sb.s_inodes_count<<"</td></tr>\n";
        html << "<tr><td class='field'>Bloques</td><td>"<<ub<<"</td><td>"<<sb.s_free_blocks_count<<"</td><td>"<<sb.s_blocks_count<<"</td></tr>\n";
        html << "<tr class='sb-footer'><td colspan='4'>Uso del FS</td></tr>\n";
        html << "</table>\n";
    }

    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repInode
void RepCommand::repInode(const std::string& diskPath,
                          const std::string& partName,
                          const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP INODE: no se puede abrir: " + diskPath);
        return;
    }

    // Leer MBR localizar partición
    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    int partStart = -1;
    for (int i = 0; i < 4; i++) {
        char nb[17] = {0};
        strncpy(nb, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(nb) == partName && mbr.mbr_partitions[i].part_start > 0) {
            partStart = mbr.mbr_partitions[i].part_start;
            break;
        }
    }
    if (partStart == -1) {
        Logger::error("REP INODE: particion '" + partName + "' no encontrada");
        disk.close(); return;
    }

    // Leer SuperBlock
    disk.seekg(partStart, std::ios::beg);
    SuperBlock sb;
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    if (sb.s_magic != 0xEF53) {
        Logger::error("REP INODE: magic invalido, ejecuta mkfs primero");
        disk.close(); return;
    }

    // Leer bitmap de inodos
    disk.seekg(sb.s_bm_inode_start, std::ios::beg);
    std::string bmInode(sb.s_inodes_count, '0');
    disk.read(&bmInode[0], sb.s_inodes_count);

    // Recolectar inodos 
    std::vector<std::pair<int, Inode>> used;
    for (int i = 0; i < sb.s_inodes_count; i++) {
        if (i < (int)bmInode.size() && bmInode[i] == '1') {
            disk.seekg(sb.s_inode_start + i * (int)sizeof(Inode), std::ios::beg);
            Inode inode;
            disk.read(reinterpret_cast<char*>(&inode), sizeof(Inode));
            used.push_back({i, inode});
        }
    }
    disk.close();

    // CSS 
    std::string css = R"(
  .card-flow { display: flex; flex-wrap: wrap; align-items: flex-start; gap: 0; }
  .inode-card { border: 2px solid #888; min-width: 190px; background: #fff;
                font-size: 12px; margin-bottom: 10px; }
  .card-title { background: #bdbdbd; font-weight: bold; text-align: center;
                padding: 4px 6px; border-bottom: 1px solid #999; font-size: 13px; }
  .card-row   { display: flex; border-bottom: 1px solid #e0e0e0; }
  .card-row:last-child { border-bottom: none; }
  .card-field { padding: 3px 8px; font-weight: bold; min-width: 95px;
                border-right: 1px solid #e0e0e0; background: #f5f5f5; }
  .card-val   { padding: 3px 8px; }
  .arrow-sep  { display: flex; align-items: center; font-size: 22px;
                color: #555; padding: 0 6px; margin-bottom: 10px; }
)";

    std::ostringstream html;
    html << htmlBase("Reporte Inodos - " + partName, css);
    html << "<div class='mbr-title'>REPORTE DE INODOS</div>\n";

    if (used.empty()) {
        html << "<p style='padding:16px;color:#888;'>No hay inodos en uso.</p>\n";
    } else {
        html << "<div class='card-flow'>\n";
        for (size_t k = 0; k < used.size(); k++) {
            int idx       = used[k].first;
            const Inode& in = used[k].second;
            std::string typeStr = (in.i_type == '1') ? "Archivo" : "Carpeta";
            char permBuf[4] = {0};
            strncpy(permBuf, in.i_perm, 3);

            html << "<div class='inode-card'>\n";
            html << "<div class='card-title'>Inodo " << idx
                 << " (" << typeStr << ")</div>\n";

            auto row = [&](const std::string& f, const std::string& v) {
                html << "<div class='card-row'>"
                     << "<span class='card-field'>" << f << "</span>"
                     << "<span class='card-val'>"   << v << "</span>"
                     << "</div>\n";
            };

            row("i_uid",   std::to_string(in.i_uid));
            row("i_gid",   std::to_string(in.i_gid));
            row("i_size",  std::to_string(in.i_s));
            row("i_atime", timeToString(in.i_atime));
            row("i_ctime", timeToString(in.i_ctime));
            row("i_mtime", timeToString(in.i_mtime));

            for (int b = 0; b < 15; b++) {
                if (in.i_block[b] == -1) continue;
                std::string label;
                if      (b < 12)  label = "i_block_" + std::to_string(b + 1);
                else if (b == 12) label = "i_block_ind1";
                else if (b == 13) label = "i_block_ind2";
                else              label = "i_block_ind3";
                row(label, std::to_string(in.i_block[b]));
            }
            row("i_type", std::string(1, in.i_type));
            row("i_perm", std::string(permBuf));

            html << "</div>\n"; // inode

            if (k + 1 < used.size())
                html << "<div class='arrow-sep'>&#8594;</div>\n";
        }
        html << "</div>\n"; 
    }

    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repBlock
void RepCommand::repBlock(const std::string& diskPath,
                          const std::string& partName,
                          const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP BLOCK: no se puede abrir: " + diskPath);
        return;
    }

    // MBR partición
    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    int partStart = -1;
    for (int i = 0; i < 4; i++) {
        char nb[17] = {0};
        strncpy(nb, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(nb) == partName && mbr.mbr_partitions[i].part_start > 0) {
            partStart = mbr.mbr_partitions[i].part_start;
            break;
        }
    }
    if (partStart == -1) {
        Logger::error("REP BLOCK: particion '" + partName + "' no encontrada");
        disk.close(); return;
    }

    // SuperBlock
    disk.seekg(partStart, std::ios::beg);
    SuperBlock sb;
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    if (sb.s_magic != 0xEF53) {
        Logger::error("REP BLOCK: magic invalido, ejecuta mkfs primero");
        disk.close(); return;
    }

    // Bitmap inodos 
    // F FolderBlock A FileBlock P PointerBlock
    disk.seekg(sb.s_bm_inode_start, std::ios::beg);
    std::string bmInode(sb.s_inodes_count, '0');
    disk.read(&bmInode[0], sb.s_inodes_count);

    std::map<int, char> blockType; // blockIdx

    for (int i = 0; i < sb.s_inodes_count; i++) {
        if (i >= (int)bmInode.size() || bmInode[i] != '1') continue;
        disk.seekg(sb.s_inode_start + i * (int)sizeof(Inode), std::ios::beg);
        Inode inode;
        disk.read(reinterpret_cast<char*>(&inode), sizeof(Inode));

        char directType = (inode.i_type == '0') ? 'F' : 'A';

        // Bloques directos
        for (int b = 0; b < 12; b++) {
            if (inode.i_block[b] != -1)
                blockType[inode.i_block[b]] = directType;
        }
        // Bloques indirectos y lo que apuntan
        for (int b = 12; b < 15; b++) {
            if (inode.i_block[b] == -1) continue;
            blockType[inode.i_block[b]] = 'P';
            // Leer el bloque de apuntadores 
            long long pOff = (long long)sb.s_block_start
                           + (long long)inode.i_block[b] * (long long)sizeof(FolderBlock);
            disk.seekg(pOff, std::ios::beg);
            PointerBlock pb;
            disk.read(reinterpret_cast<char*>(&pb), sizeof(PointerBlock));
            for (int p = 0; p < 16; p++) {
                if (pb.b_pointers[p] != -1)
                    blockType[pb.b_pointers[p]] = directType;
            }
        }
    }

    // Bitmap de bloques
    disk.seekg(sb.s_bm_block_start, std::ios::beg);
    std::string bmBlock(sb.s_blocks_count, '0');
    disk.read(&bmBlock[0], sb.s_blocks_count);

    std::vector<int> usedBlocks;
    for (int i = 0; i < sb.s_blocks_count; i++) {
        if (i < (int)bmBlock.size() && bmBlock[i] == '1')
            usedBlocks.push_back(i);
    }

    std::string css = R"(
  .card-flow  { display: flex; flex-wrap: wrap; align-items: flex-start; gap: 0; }
  .block-card { border: 2px solid #888; min-width: 200px; background: #fff;
                font-size: 12px; margin-bottom: 10px; }
  .card-title { background: #bdbdbd; font-weight: bold; text-align: center;
                padding: 4px 6px; border-bottom: 1px solid #999; font-size: 13px; }
  .card-row   { display: flex; border-bottom: 1px solid #e0e0e0; }
  .card-row:last-child { border-bottom: none; }
  .card-field { padding: 3px 8px; font-weight: bold; min-width: 80px;
                border-right: 1px solid #e0e0e0; background: #f5f5f5; }
  .card-val   { padding: 3px 8px; word-break: break-all; max-width: 220px; }
  .arrow-sep  { display: flex; align-items: center; font-size: 22px;
                color: #555; padding: 0 6px; margin-bottom: 10px; }
)";

    std::ostringstream html;
    html << htmlBase("Reporte Bloques - " + partName, css);
    html << "<div class='mbr-title'>REPORTE DE BLOQUES</div>\n";

    if (usedBlocks.empty()) {
        html << "<p style='padding:16px;color:#888;'>No hay bloques en uso.</p>\n";
    } else {
        html << "<div class='card-flow'>\n";

        for (size_t k = 0; k < usedBlocks.size(); k++) {
            int bIdx = usedBlocks[k];
            char bType = blockType.count(bIdx) ? blockType[bIdx] : 'A';
            long long offset = (long long)sb.s_block_start
                             + (long long)bIdx * (long long)sizeof(FolderBlock);
            disk.seekg(offset, std::ios::beg);

            if (bType == 'F') {
                //Bloque Carpeta 
                FolderBlock fb;
                disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));

                html << "<div class='block-card'>\n";
                html << "<div class='card-title'>Bloque Carpeta " << bIdx << "</div>\n";
                html << "<div class='card-row'>"
                     << "<span class='card-field'>b_name</span>"
                     << "<span class='card-val'><b>b_inodo</b></span>"
                     << "</div>\n";
                for (int e = 0; e < 4; e++) {
                    char nm[13] = {0};
                    strncpy(nm, fb.b_content[e].b_name, 12);
                    html << "<div class='card-row'>"
                         << "<span class='card-field'>" << nm << "</span>"
                         << "<span class='card-val'>" << fb.b_content[e].b_inodo << "</span>"
                         << "</div>\n";
                }
                html << "</div>\n";

            } else if (bType == 'P') {
                // Bloque Apuntadores 
                PointerBlock pb;
                disk.read(reinterpret_cast<char*>(&pb), sizeof(PointerBlock));

                std::ostringstream ptrs;
                for (int p = 0; p < 16; p++) {
                    ptrs << pb.b_pointers[p];
                    if (p < 15) ptrs << ", ";
                }
                html << "<div class='block-card'>\n";
                html << "<div class='card-title'>Bloque Apuntadores " << bIdx << "</div>\n";
                html << "<div class='card-row'>"
                     << "<span class='card-val' style='padding:4px 8px'>"
                     << ptrs.str() << "</span></div>\n";
                html << "</div>\n";

            } else {
                // Bloque Archivo
                FileBlock fb;
                disk.read(reinterpret_cast<char*>(&fb), sizeof(FileBlock));

                char raw[65] = {0};
                memcpy(raw, fb.b_content, 64);
                std::string escaped;
                for (int c = 0; c < 64 && raw[c] != '\0'; c++) {
                    char ch = raw[c];
                    if      (ch == '<')  escaped += "&lt;";
                    else if (ch == '>')  escaped += "&gt;";
                    else if (ch == '&')  escaped += "&amp;";
                    else if (ch == '\n') escaped += "\\n";
                    else if (ch >= 32 && ch < 127) escaped += ch;
                }
                html << "<div class='block-card'>\n";
                html << "<div class='card-title'>Bloque Archivo " << bIdx << "</div>\n";
                html << "<div class='card-row'>"
                     << "<span class='card-val' style='padding:4px 8px;word-break:break-all'>"
                     << escaped << "</span></div>\n";
                html << "</div>\n";
            }

            if (k + 1 < usedBlocks.size())
                html << "<div class='arrow-sep'>&#8594;</div>\n";
        }

        html << "</div>\n"; 
    }

    disk.close();
    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repBmInode
void RepCommand::repBmInode(const std::string& diskPath,
                             const std::string& partName,
                             const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP BM_INODE: no se puede abrir: " + diskPath);
        return;
    }

    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    int partStart = -1;
    for (int i = 0; i < 4; i++) {
        char nb[17] = {0};
        strncpy(nb, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(nb) == partName && mbr.mbr_partitions[i].part_start > 0) {
            partStart = mbr.mbr_partitions[i].part_start;
            break;
        }
    }
    if (partStart == -1) {
        Logger::error("REP BM_INODE: particion '" + partName + "' no encontrada");
        disk.close(); return;
    }

    disk.seekg(partStart, std::ios::beg);
    SuperBlock sb;
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    if (sb.s_magic != 0xEF53) {
        Logger::error("REP BM_INODE: magic invalido, ejecuta mkfs primero");
        disk.close(); return;
    }

    disk.seekg(sb.s_bm_inode_start, std::ios::beg);
    std::string bm(sb.s_inodes_count, '0');
    disk.read(&bm[0], sb.s_inodes_count);
    disk.close();

    //HTML
    std::string css = R"(
  .bm-title { background: #37474f; color: #fff; text-align: center;
              font-size: 15px; font-weight: bold; padding: 8px; margin-bottom: 8px; }
  .bm-wrap  { background: #263238; color: #a5d6a7; font-family: monospace;
              font-size: 14px; padding: 16px; border-radius: 4px;
              line-height: 1.8; letter-spacing: 2px; white-space: pre; }
  .bm-used  { color: #ef9a9a; font-weight: bold; }
  .bm-info  { font-size: 12px; color: #777; margin-top: 8px; }
)";

    std::ostringstream html;
    html << htmlBase("Reporte BM_INODE - " + partName, css);
    html << "<div class='bm-title'>BITMAP DE INODOS</div>\n";
    html << "<div class='bm-wrap'>";

    int cols = 20;
    for (int i = 0; i < (int)bm.size(); i++) {
        if (i > 0 && i % cols == 0) html << "\n";
        if (bm[i] == '1')
            html << "<span class='bm-used'>1</span>";
        else
            html << "0";
    }
    html << "</div>\n";

    int usados = 0;
    for (char c : bm) if (c == '1') usados++;
    html << "<p class='bm-info'>Total: " << sb.s_inodes_count
         << " &nbsp;|&nbsp; Usados: " << usados
         << " &nbsp;|&nbsp; Libres: " << (sb.s_inodes_count - usados)
         << " &nbsp;|&nbsp; <span style='color:#ef9a9a'>&#9632;</span> = usado"
         << " &nbsp; 0 = libre</p>\n";

    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repBmBlock
void RepCommand::repBmBlock(const std::string& diskPath,
                             const std::string& partName,
                             const std::string& outputPath) {
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP BM_BLOCK: no se puede abrir: " + diskPath);
        return;
    }

    MBR mbr;
    disk.read(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    int partStart = -1;
    for (int i = 0; i < 4; i++) {
        char nb[17] = {0};
        strncpy(nb, mbr.mbr_partitions[i].part_name, 16);
        if (std::string(nb) == partName && mbr.mbr_partitions[i].part_start > 0) {
            partStart = mbr.mbr_partitions[i].part_start;
            break;
        }
    }
    if (partStart == -1) {
        Logger::error("REP BM_BLOCK: particion '" + partName + "' no encontrada");
        disk.close(); return;
    }

    disk.seekg(partStart, std::ios::beg);
    SuperBlock sb;
    disk.read(reinterpret_cast<char*>(&sb), sizeof(SuperBlock));
    if (sb.s_magic != 0xEF53) {
        Logger::error("REP BM_BLOCK: magic invalido, ejecuta mkfs primero");
        disk.close(); return;
    }

    disk.seekg(sb.s_bm_block_start, std::ios::beg);
    std::string bm(sb.s_blocks_count, '0');
    disk.read(&bm[0], sb.s_blocks_count);
    disk.close();

    std::string css = R"(
  .bm-title { background: #37474f; color: #fff; text-align: center;
              font-size: 15px; font-weight: bold; padding: 8px; margin-bottom: 8px; }
  .bm-wrap  { background: #263238; color: #80cbc4; font-family: monospace;
              font-size: 14px; padding: 16px; border-radius: 4px;
              line-height: 1.8; letter-spacing: 2px; white-space: pre; }
  .bm-used  { color: #ef9a9a; font-weight: bold; }
  .bm-info  { font-size: 12px; color: #777; margin-top: 8px; }
)";

    std::ostringstream html;
    html << htmlBase("Reporte BM_BLOCK - " + partName, css);
    html << "<div class='bm-title'>BITMAP DE BLOQUES</div>\n";
    html << "<div class='bm-wrap'>";

    int cols = 20;
    for (int i = 0; i < (int)bm.size(); i++) {
        if (i > 0 && i % cols == 0) html << "\n";
        if (bm[i] == '1')
            html << "<span class='bm-used'>1</span>";
        else
            html << "0";
    }
    html << "</div>\n";

    int usados = 0;
    for (char c : bm) if (c == '1') usados++;
    html << "<p class='bm-info'>Total: " << sb.s_blocks_count
         << " &nbsp;|&nbsp; Usados: " << usados
         << " &nbsp;|&nbsp; Libres: " << (sb.s_blocks_count - usados)
         << " &nbsp;|&nbsp; <span style='color:#ef9a9a'>&#9632;</span> = usado"
         << " &nbsp; 0 = libre</p>\n";

    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repLs listado de un directorio 
void RepCommand::repLs(const std::string& diskPath, const std::string& partName,
                       const std::string& outputPath, const std::string& pathFileLs) {
    int partStart = EXT2Helper::findPartitionStart(diskPath, partName);
    if (partStart < 0) {
        Logger::error("REP LS: no se encontró la partición '" + partName + "'");
        return;
    }
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("REP LS: no se pudo leer el SuperBloque");
        return;
    }
    int inodeIdx = EXT2Helper::findInodeByPath(diskPath, sb, pathFileLs);
    if (inodeIdx < 0) {
        Logger::error("REP LS: ruta no encontrada: " + pathFileLs);
        return;
    }
    Inode dirInode;
    if (!EXT2Helper::getInode(diskPath, sb, inodeIdx, dirInode)) {
        Logger::error("REP LS: no se pudo leer el inodo");
        return;
    }
    if (dirInode.i_type != '0') {
        Logger::error("REP LS: la ruta no es un directorio: " + pathFileLs);
        return;
    }

    std::map<int, std::string> uidNames, gidNames;
    int usersInode = EXT2Helper::findInodeByPath(diskPath, sb, "/users/user.txt");
    if (usersInode >= 0) {
        std::string usersContent = EXT2Helper::readFile(diskPath, sb, usersInode);
        auto entries = UserHelper::parse(usersContent);
        for (auto& e : entries) {
            if (!e.empty && e.uid != 0) {
                if (e.type == 'U') uidNames[e.uid] = e.name;
                else if (e.type == 'G') gidNames[e.uid] = e.name;
            }
        }
    }

    auto digitToRwx = [](char c) -> std::string {
        int n = (c >= '0' && c <= '7') ? (c - '0') : 0;
        std::string s;
        s += (n & 4) ? 'r' : '-';
        s += (n & 2) ? 'w' : '-';
        s += (n & 1) ? 'x' : '-';
        return s;
    };
    auto permToStr = [&](const char perm[3]) -> std::string {
        return digitToRwx(perm[0]) + digitToRwx(perm[1]) + digitToRwx(perm[2]);
    };

    std::string css = R"(
  .ls-title { background: #1565c0; color: #fff; text-align: center;
              font-size: 15px; font-weight: bold; padding: 8px; margin-bottom: 6px; }
  .ls-path  { font-size: 12px; color: #555; margin-bottom: 10px; }
  .ls-table { width: 100%; border-collapse: collapse; font-size: 13px; }
  .ls-table th { background: #1565c0; color: #fff; padding: 6px 8px;
                 border: 1px solid #0d47a1; text-align: left; }
  .ls-table td { padding: 5px 8px; border: 1px solid #bbdefb; }
  .ls-table tr:nth-child(even) td { background: #e3f2fd; }
  .ls-table tr:nth-child(odd)  td { background: #fff; }
  .type-dir  { color: #1565c0; font-weight: bold; }
  .type-file { color: #33691e; }
)";
    std::ostringstream html;
    html << htmlBase("Reporte LS - " + pathFileLs, css);
    html << "<div class='ls-title'>LISTADO DE DIRECTORIO</div>\n";
    html << "<p class='ls-path'>Ruta: " << pathFileLs << "</p>\n";
    html << "<table class='ls-table'>\n";
    html << "<tr><th>Permisos</th><th>Owner</th><th>Grupo</th>"
         << "<th>Size (bytes)</th><th>Fecha</th><th>Hora</th>"
         << "<th>Tipo</th><th>Nombre</th></tr>\n";

    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP LS: no se puede abrir el disco");
        return;
    }
    for (int bi = 0; bi < 12; bi++) {
        int blockIdx = dirInode.i_block[bi];
        if (blockIdx < 0) continue;
        long offset = (long)sb.s_block_start + (long)blockIdx * sb.s_block_s;
        disk.seekg(offset, std::ios::beg);
        FolderBlock fb;
        disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));
        if (!disk) continue;

        for (int ci = 0; ci < 4; ci++) {
            if (fb.b_content[ci].b_inodo < 0) continue;
            std::string ename(fb.b_content[ci].b_name,
                              strnlen(fb.b_content[ci].b_name, 12));
            if (ename == "." || ename == "..") continue;

            Inode child;
            if (!EXT2Helper::getInode(diskPath, sb, fb.b_content[ci].b_inodo, child))
                continue;

            std::string perms = permToStr(child.i_perm);

            std::string owner = std::to_string(child.i_uid);
            if (uidNames.count(child.i_uid)) owner = uidNames[child.i_uid];

            std::string grp = std::to_string(child.i_gid);
            if (gidNames.count(child.i_gid)) grp = gidNames[child.i_gid];

            std::string fullTime = timeToString(child.i_mtime);
            std::string fecha = fullTime.substr(0, 10);
            std::string hora  = (fullTime.size() > 11) ? fullTime.substr(11) : "";

            std::string typeStr   = (child.i_type == '1') ? "archivo" : "carpeta";
            std::string typeClass = (child.i_type == '1') ? "type-file" : "type-dir";

            html << "<tr>"
                 << "<td>" << perms << "</td>"
                 << "<td>" << owner << "</td>"
                 << "<td>" << grp   << "</td>"
                 << "<td>" << child.i_s << "</td>"
                 << "<td>" << fecha << "</td>"
                 << "<td>" << hora  << "</td>"
                 << "<td class='" << typeClass << "'>" << typeStr << "</td>"
                 << "<td><strong>" << ename << "</strong></td>"
                 << "</tr>\n";
        }
    }
    disk.close();

    html << "</table>\n";
    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repFile 
void RepCommand::repFile(const std::string& diskPath, const std::string& partName,
                         const std::string& outputPath, const std::string& pathFileLs) {
    int partStart = EXT2Helper::findPartitionStart(diskPath, partName);
    if (partStart < 0) {
        Logger::error("REP FILE: no se encontró la partición '" + partName + "'");
        return;
    }
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("REP FILE: no se pudo leer el SuperBloque");
        return;
    }
    int inodeIdx = EXT2Helper::findInodeByPath(diskPath, sb, pathFileLs);
    if (inodeIdx < 0) {
        Logger::error("REP FILE: ruta no encontrada: " + pathFileLs);
        return;
    }
    Inode fileInode;
    if (!EXT2Helper::getInode(diskPath, sb, inodeIdx, fileInode)) {
        Logger::error("REP FILE: no se pudo leer el inodo");
        return;
    }
    if (fileInode.i_type != '1') {
        Logger::error("REP FILE: la ruta no es un archivo: " + pathFileLs);
        return;
    }

    std::string content = EXT2Helper::readFile(diskPath, sb, inodeIdx);

    // Nombre del archivo desde la ruta
    std::string filename = pathFileLs;
    size_t slashPos = pathFileLs.find_last_of('/');
    if (slashPos != std::string::npos) filename = pathFileLs.substr(slashPos + 1);

    std::string escaped;
    escaped.reserve(content.size());
    for (char c : content) {
        if      (c == '<') escaped += "&lt;";
        else if (c == '>') escaped += "&gt;";
        else if (c == '&') escaped += "&amp;";
        else                escaped += c;
    }

    std::string css = R"(
  .file-title   { background: #33691e; color: #fff; text-align: center;
                  font-size: 15px; font-weight: bold; padding: 8px; }
  .file-name    { background: #f9fbe7; border-left: 4px solid #7cb342;
                  padding: 8px 12px; font-size: 14px; font-weight: bold;
                  color: #33691e; margin: 10px 0 4px; }
  .file-content { background: #fff; border: 1px solid #c5e1a5;
                  border-radius: 4px; padding: 14px;
                  font-family: monospace; font-size: 13px;
                  white-space: pre-wrap; word-break: break-all;
                  min-height: 60px; margin-bottom: 8px; }
  .file-meta    { font-size: 12px; color: #777; margin-top: 6px; }
)";
    std::ostringstream html;
    html << htmlBase("Reporte FILE - " + filename, css);
    html << "<div class='file-title'>CONTENIDO DE ARCHIVO</div>\n";
    html << "<div class='file-name'>&#128196; " << filename << "</div>\n";
    html << "<div class='file-content'>" << escaped << "</div>\n";
    html << "<p class='file-meta'>Ruta: " << pathFileLs
         << " &nbsp;|&nbsp; Tama&ntilde;o: " << fileInode.i_s << " bytes"
         << " &nbsp;|&nbsp; Modificado: " << timeToString(fileInode.i_mtime)
         << " &nbsp;|&nbsp; Creado: " << timeToString(fileInode.i_ctime) << "</p>\n";
    html << htmlFooter();
    writeReport(html.str(), outputPath);
}

// repTree  árbol 
void RepCommand::repTree(const std::string& diskPath, const std::string& partName,
                         const std::string& outputPath) {
    int partStart = EXT2Helper::findPartitionStart(diskPath, partName);
    if (partStart < 0) {
        Logger::error("REP TREE: no se encontro la particion '" + partName + "'");
        return;
    }
    SuperBlock sb;
    if (!EXT2Helper::getSuperBlock(diskPath, partStart, sb)) {
        Logger::error("REP TREE: no se pudo leer el SuperBloque");
        return;
    }
    std::ifstream disk(diskPath, std::ios::binary);
    if (!disk.is_open()) {
        Logger::error("REP TREE: no se puede abrir el disco");
        return;
    }

    std::set<int> visited;

    auto escHtml = [](const std::string& s) -> std::string {
        std::string r;
        for (char c : s) {
            if      (c == '<') r += "&lt;";
            else if (c == '>') r += "&gt;";
            else if (c == '&') r += "&amp;";
            else if (c == '"') r += "&quot;";
            else if (c == '\n') r += "\\n";
            else                r += c;
        }
        return r;
    };

    std::function<void(int,int,const std::string&,std::ostringstream&)>      renderFolderBlock;
    std::function<void(int,int,std::ostringstream&)>                         renderFileBlock;
    std::function<void(int,int,bool,const std::string&,std::ostringstream&)> renderPointerBlock;
    std::function<void(int,const std::string&,std::ostringstream&)>          buildNode;

    // bloques carpetas
    renderFolderBlock = [&](int blockIdx, int apIdx,
                            const std::string& currentPath,
                            std::ostringstream& out) {
        long off = (long)sb.s_block_start + (long)blockIdx * sb.s_block_s;
        disk.seekg(off, std::ios::beg);
        FolderBlock fb;
        disk.read(reinterpret_cast<char*>(&fb), sizeof(FolderBlock));
        if (!disk) { disk.clear(); return; }

        out << "<div class='hrow'>\n<div class='hcell'>\n";
        out << "<table class='tbl folder-tbl'>\n";
        out << "<tr><th colspan='2' class='th-folder'>"
            << "Bloque Carpeta #" << blockIdx
            << "<span class='ap-ref'>&nbsp;&larr;&nbsp;ap[" << apIdx << "]</span>"
            << "</th></tr>\n";
        out << "<tr><th class='th-sub'>b_name</th><th class='th-sub'>b_inodo</th></tr>\n";
        for (int ci = 0; ci < 4; ci++) {
            std::string en(fb.b_content[ci].b_name,
                           strnlen(fb.b_content[ci].b_name, 12));
            int ino = fb.b_content[ci].b_inodo;
            if (ino >= 0)
                out << "<tr><td class='entry-valid'>" << escHtml(en.empty() ? "-" : en)
                    << "</td><td class='ap-valid'>" << ino << " &rarr;</td></tr>\n";
            else
                out << "<tr><td>" << escHtml(en.empty() ? "-" : en)
                    << "</td><td class='ap-null'>-1</td></tr>\n";
        }
        out << "</table>\n</div>\n";

        bool hasKids = false;
        for (int ci = 0; ci < 4; ci++) {
            int cino = fb.b_content[ci].b_inodo;
            if (cino < 0) continue;
            std::string en(fb.b_content[ci].b_name,
                           strnlen(fb.b_content[ci].b_name, 12));
            if (en == "." || en == "..") continue;
            if (!hasKids) { out << "<div class='hchildren'>\n"; hasKids = true; }
            Inode ci_node;
            std::string childPath;
            if (EXT2Helper::getInode(diskPath, sb, cino, ci_node))
                childPath = currentPath + en + (ci_node.i_type == '0' ? "/" : "");
            else
                childPath = currentPath + en;
            buildNode(cino, childPath, out);
        }
        if (hasKids) out << "</div>\n";
        out << "</div>\n";
    };

    // bloque archivo
    renderFileBlock = [&](int blockIdx, int apIdx, std::ostringstream& out) {
        long off = (long)sb.s_block_start + (long)blockIdx * sb.s_block_s;
        disk.seekg(off, std::ios::beg);
        FileBlock fileb;
        disk.read(reinterpret_cast<char*>(&fileb), sizeof(FileBlock));
        if (!disk) { disk.clear(); return; }
        int len = (int)strnlen(fileb.b_content, 64);
        std::string content(fileb.b_content, len);

        out << "<div class='hrow'>\n<div class='hcell'>\n";
        out << "<table class='tbl file-tbl'>\n";
        out << "<tr><th class='th-file'>"
            << "Bloque Archivo #" << blockIdx
            << "<span class='ap-ref'>&nbsp;&larr;&nbsp;ap[" << apIdx << "]</span>"
            << "</th></tr>\n";
        out << "<tr><th class='th-sub'>b_content</th></tr>\n";
        out << "<tr><td class='file-cnt'>" << escHtml(content) << "</td></tr>\n";
        out << "</table>\n</div>\n</div>\n";
    };

    // Apuntador Bloque
    renderPointerBlock = [&](int blockIdx, int apIdx,
                              bool isDir, const std::string& currentPath,
                              std::ostringstream& out) {
        long off = (long)sb.s_block_start + (long)blockIdx * sb.s_block_s;
        disk.seekg(off, std::ios::beg);
        PointerBlock pb;
        disk.read(reinterpret_cast<char*>(&pb), sizeof(PointerBlock));
        if (!disk) { disk.clear(); return; }

        out << "<div class='hrow'>\n<div class='hcell'>\n";
        out << "<table class='tbl ptr-tbl'>\n";
        out << "<tr><th colspan='2' class='th-ptr'>"
            << "Bloque Apuntadores #" << blockIdx
            << "<span class='ap-ref'>&nbsp;&larr;&nbsp;ap[" << apIdx << "]</span>"
            << "</th></tr>\n";
        out << "<tr><th class='th-sub'>indice</th><th class='th-sub'>bloque</th></tr>\n";
        for (int pi = 0; pi < 16; pi++) {
            if (pb.b_pointers[pi] >= 0)
                out << "<tr><td class='field'>ap[" << pi << "]</td>"
                    << "<td class='ap-valid'>" << pb.b_pointers[pi] << " &rarr;</td></tr>\n";
            else
                out << "<tr><td class='field'>ap[" << pi << "]</td>"
                    << "<td class='ap-null'>-1</td></tr>\n";
        }
        out << "</table>\n</div>\n";

        bool hasKids = false;
        for (int pi = 0; pi < 16; pi++) {
            if (pb.b_pointers[pi] < 0) continue;
            if (!hasKids) { out << "<div class='hchildren'>\n"; hasKids = true; }
            if (isDir)
                renderFolderBlock(pb.b_pointers[pi], pi, currentPath, out);
            else
                renderFileBlock(pb.b_pointers[pi], pi, out);
        }
        if (hasKids) out << "</div>\n";
        out << "</div>\n";
    };

    // Inode node
    buildNode = [&](int inodeIdx, const std::string& currentPath,
                    std::ostringstream& out) {
        if (inodeIdx < 0 || visited.count(inodeIdx)) return;
        visited.insert(inodeIdx);

        Inode inode;
        if (!EXT2Helper::getInode(diskPath, sb, inodeIdx, inode)) return;

        bool isDir = (inode.i_type == '0');
        std::string typeStr = isDir ? "0 (carpeta)" : "1 (archivo)";
        std::string permStr(inode.i_perm, 3);

        out << "<div class='hrow'>\n<div class='hcell'>\n";
        out << "<table class='tbl inode-tbl'>\n";
        out << "<tr><th colspan='2' class='th-inode'>Inodo #" << inodeIdx << "</th></tr>\n";
        out << "<tr><td colspan='2' class='inode-path'>"
            << escHtml(currentPath) << "</td></tr>\n";
        out << "<tr><td class='field'>i_uid</td><td>"  << inode.i_uid << "</td></tr>\n";
        out << "<tr><td class='field'>i_gid</td><td>"  << inode.i_gid << "</td></tr>\n";
        out << "<tr><td class='field'>i_s</td><td>"    << inode.i_s   << " bytes</td></tr>\n";
        out << "<tr><td class='field'>i_atime</td><td>" << timeToString(inode.i_atime) << "</td></tr>\n";
        out << "<tr><td class='field'>i_ctime</td><td>" << timeToString(inode.i_ctime) << "</td></tr>\n";
        out << "<tr><td class='field'>i_mtime</td><td>" << timeToString(inode.i_mtime) << "</td></tr>\n";
        out << "<tr><td class='field'>i_type</td><td>" << typeStr  << "</td></tr>\n";
        out << "<tr><td class='field'>i_perm</td><td>" << permStr  << "</td></tr>\n";
        for (int bi = 0; bi < 15; bi++) {
            if (inode.i_block[bi] >= 0)
                out << "<tr><td class='field'>ap[" << bi << "]</td>"
                    << "<td class='ap-valid'>" << inode.i_block[bi] << " &rarr;</td></tr>\n";
            else
                out << "<tr><td class='field'>ap[" << bi << "]</td>"
                    << "<td class='ap-null'>-1</td></tr>\n";
        }
        out << "</table>\n</div>\n";

        bool hasBlks = false;
        for (int bi = 0; bi < 15; bi++) {
            if (inode.i_block[bi] < 0) continue;
            if (!hasBlks) { out << "<div class='hchildren'>\n"; hasBlks = true; }
            if (bi < 12) {
                if (isDir)
                    renderFolderBlock(inode.i_block[bi], bi, currentPath, out);
                else
                    renderFileBlock(inode.i_block[bi], bi, out);
            } else {
                renderPointerBlock(inode.i_block[bi], bi, isDir, currentPath, out);
            }
        }
        if (hasBlks) out << "</div>\n";
        out << "</div>\n";
    };

    std::ostringstream body;
    buildNode(0, "/", body);
    disk.close();

    std::string css = R"(
  body { display: block; padding: 16px; }
  .report-wrap { max-width: none; width: auto; overflow-x: auto; }
  .tree-title { background: #4a148c; color: #fff; text-align: center;
                font-size: 15px; font-weight: bold; padding: 10px;
                margin-bottom: 16px; letter-spacing: 1px; }
  /* Horizontal layout */
  .hrow { display: flex; flex-direction: row; align-items: flex-start; gap: 0; margin: 4px 0; }
  .hcell { flex: 0 0 auto; }
  .hchildren { display: flex; flex-direction: column; gap: 8px;
               padding-left: 14px; margin-left: 6px;
               border-left: 2px solid #9c27b0; }
  /* Shared table */
  .tbl { border-collapse: collapse; font-size: 11px; min-width: 160px;
         box-shadow: 1px 2px 5px rgba(0,0,0,0.18); }
  .tbl td, .tbl th { border: 1px solid #bbb; padding: 2px 8px; }
  .field   { font-weight: bold; white-space: nowrap; }
  .th-sub  { font-size: 10px; font-weight: bold; color: #444; }
  /* Arrow cells */
  .ap-valid { background: #fff9c4 !important; color: #e65100; font-weight: bold; white-space: nowrap; }
  .ap-null  { color: #ccc; font-style: italic; }
  .ap-ref   { font-size: 9px; font-weight: normal; opacity: 0.8;
              background: rgba(255,255,255,0.25); border-radius: 2px; padding: 0 3px; }
  .entry-valid { font-weight: bold; }
  /* Inode purple */
  .th-inode { background: #6a1b9a; color: #fff; text-align: center;
              font-weight: bold; font-size: 12px; padding: 4px; }
  .inode-tbl td         { background: #f3e5f5; }
  .inode-tbl td.field   { background: #e1bee7; }
  .inode-tbl .th-sub    { background: #ce93d8; }
  .inode-path { background: #ede7f6 !important; font-size: 10px;
                font-style: italic; text-align: center;
                color: #4a148c; padding: 2px 4px !important; }
  /* Folder orange */
  .th-folder { background: #e65100; color: #fff; text-align: center;
               font-weight: bold; font-size: 12px; padding: 4px; }
  .folder-tbl td        { background: #fff3e0; }
  .folder-tbl .th-sub   { background: #ffe0b2; }
  /* File green */
  .th-file { background: #2e7d32; color: #fff; text-align: center;
             font-weight: bold; font-size: 12px; padding: 4px; }
  .file-tbl td          { background: #e8f5e9; }
  .file-tbl .th-sub     { background: #c8e6c9; }
  .file-cnt { font-family: monospace; white-space: pre-wrap;
              word-break: break-all; max-width: 200px; }
  /* Pointer blue */
  .th-ptr { background: #1565c0; color: #fff; text-align: center;
            font-weight: bold; font-size: 12px; padding: 4px; }
  .ptr-tbl td           { background: #e3f2fd; }
  .ptr-tbl td.field     { background: #bbdefb; }
  .ptr-tbl .th-sub      { background: #90caf9; }
)";

    std::ostringstream html;
    html << htmlBase("Reporte TREE - " + partName, css);
    html << "<div class='tree-title'>ARBOL DEL SISTEMA EXT2 &mdash; "
         << partName << "</div>\n";
    html << "<div style='overflow-x:auto;'>\n" << body.str() << "</div>\n";
    html << htmlFooter();
    writeReport(html.str(), outputPath);
}
