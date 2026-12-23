#pragma once

#include <QString>
#include <QVariantMap>
#include <QVector>

#include <functional>

struct ColumnDef {
    QString header;
    int width;
    std::function<QString(const QVariantMap&)> text;
    /// Indica si el text mostrat és una etiqueta d'interfície (traduïble)
    /// i no una dada del registre.
    bool localize = false;
    /// Camp de la base de dades que mostra la columna. Serveix per exportar
    /// i importar fulls de càlcul amb capçaleres estables.
    QString field;
};

struct FilterOption {
    QString value;
    QString label;
};

struct FilterDef {
    QString label;
    QString field;
    QVector<FilterOption> values;
};

struct TableDef {
    QString id;
    QString title;
    QVector<ColumnDef> columns;
    QVector<FilterDef> filters;
};

namespace tablesconfig {

/// Taules de consulta (columnes i filtres), en l'ordre de les pestanyes.
const QVector<TableDef>& tables();

}  // namespace tablesconfig
