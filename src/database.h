#pragma once

#include <QString>
#include <QVariantMap>
#include <QVector>

namespace database {

/// Ruta del fitxer SQLite.
///
/// Ordre de cerca:
///   1. Variable d'entorn CATEQUESI_DB (útil per a proves o perfils).
///   2. catequesi.db al costat de l'executable (desplegament portable).
///   3. catequesi.db al directori de treball (execució des de l'arrel
///      del projecte amb el binari a build/).
///   4. catequesi.db al costat de l'executable (es crearà de nou).
QString path();

/// Crea la taula `people` si no existeix.
void init();

/// Retorna tots els registres, opcionalment filtrats per nom/cognoms/codi.
QVector<QVariantMap> getAll(const QString& search = QString());

/// Retorna un registre per id, o un mapa buit si no existeix.
QVariantMap getOne(int id);

/// Insereix un registre i retorna el seu id.
int create(const QVariantMap& data);

/// Actualitza un registre existent.
void update(int id, const QVariantMap& data);

/// Elimina un registre per id.
void deleteById(int id);

}  // namespace database
