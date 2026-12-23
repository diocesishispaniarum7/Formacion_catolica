#pragma once

#include "config.h"

#include <QString>
#include <QVector>

/// Opcions personalitzades dels desplegables del formulari.
///
/// Les opcions per defecte viuen a `config.cpp`. Les personalitzacions es
/// desen a `QSettings` amb la clau `selectOptions/<camp>` en format JSON.
namespace optionsstore {

/// Opcions efectives del camp: les personalitzades si existeixen o les
/// opcions per defecte altrament.
QVector<config::FieldOption> optionsFor(const config::FieldDef& field);

/// Indica si el camp té una configuració pròpia desada.
bool isCustomized(const QString& fieldId);

/// Desa una llista d'opcions. Una llista buida restaura els valors per defecte.
void save(const QString& fieldId, const QVector<config::FieldOption>& options);

/// Elimina la personalització i torna a les opcions per defecte.
void reset(const QString& fieldId);

}  // namespace optionsstore
