#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

/// Lectura i escriptura de fulls de càlcul XLSX sense dependències externes
/// (només zlib per descomprimir els fitxers generats per Excel/LibreOffice).
namespace xlsx {

struct Sheet {
    QStringList headers;
    QVector<QStringList> rows;
};

/// Genera un llibre XLSX d'un sol full. La primera fila conté les capçaleres.
QByteArray exportSheet(const Sheet& sheet, const QString& sheetName);

/// Llegeix la primera fila com a capçaleres i la resta com a files.
/// Retorna fals i omple `error` si el fitxer no és un XLSX vàlid.
bool importSheet(const QString& path, Sheet* sheet, QString* error);

}  // namespace xlsx
