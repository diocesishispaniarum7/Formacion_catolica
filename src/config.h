#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace config {

struct FieldOption {
    QString value;
    QString label;
};

struct FieldDef {
    QString id;
    QString label;
    QString type;  // "text" o "select"
    QVector<FieldOption> options;
};

struct SectionDef {
    QString title;
    QString color;
    QVector<FieldDef> fields;
};

/// Seccions del formulari, en l'ordre original.
const QVector<SectionDef>& sections();

/// Retorna la definició d'un camp pel seu identificador, o nullptr.
const FieldDef* findField(const QString& id);

/// Llista plana de tots els identificadors de camp (ordre de la taula SQLite).
QStringList allFields();

}  // namespace config
