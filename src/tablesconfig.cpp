#include "tablesconfig.h"

#include "config.h"
#include "optionsstore.h"

namespace tablesconfig {
namespace {

ColumnDef fieldColumn(const QString& field, const QString& header, int width)
{
    return ColumnDef{
        header,
        width,
        [field](const QVariantMap& row) { return row.value(field).toString(); },
        false,
        field,
    };
}

QString optionLabel(const QVariantMap& row, const QString& fieldId)
{
    const QString value = row.value(fieldId).toString();
    const config::FieldDef* field = config::findField(fieldId);
    if (field != nullptr) {
        for (const config::FieldOption& option : optionsstore::optionsFor(*field)) {
            if (option.value == value) {
                return option.label;
            }
        }
    }
    return value;
}

ColumnDef modelColumn(const QString& fieldId, const QString& header, int width)
{
    const config::FieldDef* field = config::findField(fieldId);
    if (field != nullptr && field->type == QStringLiteral("select")) {
        return ColumnDef{
            header,
            width,
            [fieldId](const QVariantMap& row) {
                return optionLabel(row, fieldId);
            },
            true,
            fieldId,
        };
    }
    return ColumnDef{
        header,
        width,
        [fieldId](const QVariantMap& row) {
            return row.value(fieldId).toString();
        },
        false,
        fieldId,
    };
}

/// Vista completa: reprodueix la pestanya DADES del full de càlcul original,
/// amb totes les columnes i en el mateix ordre.
TableDef completeTable()
{
    const QVector<ColumnDef> columns = {
        ColumnDef{
            QStringLiteral("ID"),
            55,
            [](const QVariantMap& row) {
                return row.value(QStringLiteral("id")).toString();
            },
            false,
            QStringLiteral("id"),
        },
        modelColumn(QStringLiteral("text_nom"), QStringLiteral("NOM"), 130),
        modelColumn(QStringLiteral("text_cognoms"), QStringLiteral("COGNOMS"), 160),
        modelColumn(QStringLiteral("text_carrer"), QStringLiteral("CARRER"), 190),
        modelColumn(QStringLiteral("text_poblacio"), QStringLiteral("POBLACIÓ"), 120),
        modelColumn(QStringLiteral("text_cp"), QStringLiteral("C.P."), 70),
        modelColumn(QStringLiteral("text_mail"), QStringLiteral("MAIL"), 200),
        modelColumn(QStringLiteral("text_telcasa"), QStringLiteral("TEL. CASA"), 105),
        modelColumn(QStringLiteral("text_mobil"), QStringLiteral("TEL. MÒBIL"), 105),
        modelColumn(QStringLiteral("text_llocnaix"), QStringLiteral("LLOC DE NAIX"), 120),
        modelColumn(QStringLiteral("text_datanaix"), QStringLiteral("DATA NAIX"), 100),
        modelColumn(QStringLiteral("text_pare"), QStringLiteral("NOM PARE"), 150),
        modelColumn(QStringLiteral("text_telpare"), QStringLiteral("TELEFON PARE"), 105),
        modelColumn(QStringLiteral("text_mare"), QStringLiteral("NOM MARE"), 150),
        modelColumn(QStringLiteral("text_telmare"), QStringLiteral("TELEFON MARE"), 105),
        modelColumn(QStringLiteral("text_tutor"), QStringLiteral("NOM TUTOR"), 140),
        modelColumn(QStringLiteral("text_teltutor"), QStringLiteral("TELEFON TUTOR"), 105),
        modelColumn(QStringLiteral("select_casamentpares"),
                    QStringLiteral("CASAMENT"), 120),
        modelColumn(QStringLiteral("select_viuamb"), QStringLiteral("VIU AMB"), 95),
        modelColumn(QStringLiteral("text_totalgermans"),
                    QStringLiteral("TOTAL GERMANS"), 80),
        modelColumn(QStringLiteral("text_llococupa"),
                    QStringLiteral("LLOC QUE OCUPA"), 80),
        modelColumn(QStringLiteral("text_collegi"), QStringLiteral("COL.LEGI"), 170),
        modelColumn(QStringLiteral("text_poblacioescola"),
                    QStringLiteral("POBLACIÓ ESCOLA"), 140),
        modelColumn(QStringLiteral("select_nivellesc"),
                    QStringLiteral("NIVELL ESC."), 95),
        modelColumn(QStringLiteral("select_cursesc"), QStringLiteral("CURS ESC"), 75),
        modelColumn(QStringLiteral("select_religio"), QStringLiteral("RELIGIÓ"), 80),
        modelColumn(QStringLiteral("text_llocbapt"),
                    QStringLiteral("LLOC DE BAPT"), 160),
        modelColumn(QStringLiteral("text_databapt"),
                    QStringLiteral("DATA BAPT"), 100),
        modelColumn(QStringLiteral("select_partida"), QStringLiteral("PARTIDA"), 85),
        modelColumn(QStringLiteral("text_diocbapt"), QStringLiteral("DIOC. BAPT"), 120),
        modelColumn(QStringLiteral("text_tom"), QStringLiteral("TOM"), 55),
        modelColumn(QStringLiteral("text_foli"), QStringLiteral("FOLI"), 55),
        modelColumn(QStringLiteral("text_numero"), QStringLiteral("NÚMERO"), 70),
        modelColumn(QStringLiteral("text_lloc1acomunio"),
                    QStringLiteral("LLOC DE LA 1A COMUNIÓ"), 170),
        modelColumn(QStringLiteral("text_anycom"), QStringLiteral("ANY COM."), 80),
        modelColumn(QStringLiteral("text_diacomunio"),
                    QStringLiteral("DIA 1A COMUNIÓ"), 105),
        modelColumn(QStringLiteral("select_hora"),
                    QStringLiteral("HORA 1A COMUNIÓ"), 95),
        modelColumn(QStringLiteral("select_catequesi"),
                    QStringLiteral("CATEQUESI DE"), 120),
        modelColumn(QStringLiteral("select_diacatequesi"),
                    QStringLiteral("DIA CAT"), 105),
        modelColumn(QStringLiteral("select_horacatequesi"),
                    QStringLiteral("HORA CAT"), 95),
        modelColumn(QStringLiteral("select_curscatequesi"),
                    QStringLiteral("CURS CATEQ."), 90),
        modelColumn(QStringLiteral("select_pagat"), QStringLiteral("PAGAT"), 75),
        modelColumn(QStringLiteral("text_catequista"),
                    QStringLiteral("CATEQUISTA"), 140),
        modelColumn(QStringLiteral("text_aula"), QStringLiteral("AULA"), 75),
        modelColumn(QStringLiteral("text_observacions"),
                    QStringLiteral("OBSERVACIONS"), 280),
    };

    return TableDef{
        QStringLiteral("completa"),
        QStringLiteral("🗂️ Base de dades completa"),
        columns,
        {},
    };
}

QString nivellLabel(const QVariantMap& row)
{
    return row.value(QStringLiteral("select_nivellesc")).toString().toUpper();
}

QString religioLabel(const QVariantMap& row)
{
    return row.value(QStringLiteral("select_religio")).toString() == QStringLiteral("si")
               ? QStringLiteral("SÍ")
               : QStringLiteral("NO");
}

QString partidaLabel(const QVariantMap& row)
{
    const QString value = row.value(QStringLiteral("select_partida")).toString();
    if (value == QStringLiteral("si")) {
        return QStringLiteral("SÍ");
    }
    if (value == QStringLiteral("no")) {
        return QStringLiteral("NO");
    }
    if (value == QStringLiteral("nobatejat")) {
        return QStringLiteral("NO BATEJAT");
    }
    return value.isEmpty() ? QStringLiteral("-") : value;
}

QString catequesiLabel(const QVariantMap& row)
{
    const QString value = row.value(QStringLiteral("select_catequesi")).toString();
    return value.isEmpty() ? QStringLiteral("-") : value.toUpper();
}

QString diaLabel(const QVariantMap& row)
{
    return row.value(QStringLiteral("select_diacatequesi")).toString().toUpper();
}

QString pagatLabel(const QVariantMap& row)
{
    return row.value(QStringLiteral("select_pagat")).toString() == QStringLiteral("si")
               ? QStringLiteral("SÍ")
               : QStringLiteral("NO");
}

const QVector<TableDef>& buildTables()
{
    static const QVector<TableDef> tables = {
        completeTable(),
        {
            QStringLiteral("personals"),
            QStringLiteral("👤 Personals"),
            {
                fieldColumn(QStringLiteral("text_codi"), QStringLiteral("Codi"), 70),
                fieldColumn(QStringLiteral("text_nom"), QStringLiteral("Nom"), 110),
                fieldColumn(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms"), 140),
                fieldColumn(QStringLiteral("text_carrer"), QStringLiteral("Carrer"), 140),
                fieldColumn(QStringLiteral("text_poblacio"), QStringLiteral("Població"), 110),
                fieldColumn(QStringLiteral("text_cp"), QStringLiteral("CP"), 70),
                fieldColumn(QStringLiteral("text_mail"), QStringLiteral("Mail"), 160),
                fieldColumn(QStringLiteral("text_telcasa"), QStringLiteral("Tel. Casa"), 100),
                fieldColumn(QStringLiteral("text_mobil"), QStringLiteral("Mòbil"), 100),
                fieldColumn(QStringLiteral("text_llocnaix"), QStringLiteral("Lloc naix."), 110),
                fieldColumn(QStringLiteral("text_datanaix"), QStringLiteral("Data naix."), 90),
            },
            {},
        },
        {
            QStringLiteral("familiars"),
            QStringLiteral("👨‍👩‍👧 Familiars"),
            {
                fieldColumn(QStringLiteral("text_nom"), QStringLiteral("Nom"), 100),
                fieldColumn(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms"), 120),
                fieldColumn(QStringLiteral("text_pare"), QStringLiteral("Pare"), 110),
                fieldColumn(QStringLiteral("text_telpare"), QStringLiteral("Tel. Pare"), 90),
                fieldColumn(QStringLiteral("text_mare"), QStringLiteral("Mare"), 110),
                fieldColumn(QStringLiteral("text_telmare"), QStringLiteral("Tel. Mare"), 90),
                fieldColumn(QStringLiteral("text_tutor"), QStringLiteral("Tutor"), 100),
                fieldColumn(QStringLiteral("text_teltutor"), QStringLiteral("Tel. Tutor"), 90),
                fieldColumn(QStringLiteral("select_casamentpares"),
                            QStringLiteral("Casament Pares"), 120),
                fieldColumn(QStringLiteral("select_viuamb"), QStringLiteral("Viu amb"), 90),
                fieldColumn(QStringLiteral("text_totalgermans"), QStringLiteral("Germans"), 70),
                fieldColumn(QStringLiteral("text_llococupa"), QStringLiteral("Lloc"), 60),
            },
            {},
        },
        {
            QStringLiteral("escolars"),
            QStringLiteral("🏫 Escolars"),
            {
                fieldColumn(QStringLiteral("text_nom"), QStringLiteral("Nom"), 110),
                fieldColumn(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms"), 140),
                fieldColumn(QStringLiteral("text_collegi"), QStringLiteral("Col·legi"), 160),
                fieldColumn(QStringLiteral("text_poblacioescola"),
                            QStringLiteral("Població Escola"), 130),
                ColumnDef{QStringLiteral("Nivell"), 80, nivellLabel, true,
                          QStringLiteral("select_nivellesc")},
                ColumnDef{QStringLiteral("Religió"), 70, religioLabel, true,
                          QStringLiteral("select_religio")},
                fieldColumn(QStringLiteral("select_cursesc"), QStringLiteral("Curs"), 60),
            },
            {
                {
                    QStringLiteral("Nivell"),
                    QStringLiteral("select_nivellesc"),
                    {
                        {QString(), QStringLiteral("Tots els nivells")},
                        {QStringLiteral("pri"), QStringLiteral("PRI")},
                        {QStringLiteral("es"), QStringLiteral("ES")},
                        {QStringLiteral("bat"), QStringLiteral("BAT")},
                    },
                },
                {
                    QStringLiteral("Curs"),
                    QStringLiteral("select_cursesc"),
                    {
                        {QString(), QStringLiteral("Tots els cursos")},
                        {QStringLiteral("1"), QStringLiteral("Curs 1")},
                        {QStringLiteral("2"), QStringLiteral("Curs 2")},
                        {QStringLiteral("3"), QStringLiteral("Curs 3")},
                        {QStringLiteral("4"), QStringLiteral("Curs 4")},
                        {QStringLiteral("5"), QStringLiteral("Curs 5")},
                        {QStringLiteral("6"), QStringLiteral("Curs 6")},
                    },
                },
            },
        },
        {
            QStringLiteral("parroquials"),
            QStringLiteral("✝️ Parroquials"),
            {
                fieldColumn(QStringLiteral("text_nom"), QStringLiteral("Nom"), 100),
                fieldColumn(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms"), 120),
                fieldColumn(QStringLiteral("text_llocbapt"),
                            QStringLiteral("Lloc Baptisme"), 140),
                fieldColumn(QStringLiteral("text_databapt"),
                            QStringLiteral("Data Baptisme"), 100),
                ColumnDef{QStringLiteral("Partida"), 90, partidaLabel, true,
                          QStringLiteral("select_partida")},
                fieldColumn(QStringLiteral("text_diocbapt"), QStringLiteral("Diòcesi"), 110),
                fieldColumn(QStringLiteral("text_tom"), QStringLiteral("Tom"), 50),
                fieldColumn(QStringLiteral("text_foli"), QStringLiteral("Foli"), 50),
                fieldColumn(QStringLiteral("text_numero"), QStringLiteral("Número"), 70),
                fieldColumn(QStringLiteral("text_lloc1acomunio"),
                            QStringLiteral("Lloc 1a Comunió"), 140),
                fieldColumn(QStringLiteral("text_anycom"),
                            QStringLiteral("Any 1a Comunió"), 90),
                fieldColumn(QStringLiteral("text_diacomunio"),
                            QStringLiteral("Dia 1a Comunió"), 100),
                fieldColumn(QStringLiteral("select_hora"), QStringLiteral("Hora"), 70),
            },
            {
                {
                    QStringLiteral("Partida"),
                    QStringLiteral("select_partida"),
                    {
                        {QString(), QStringLiteral("Totes les partides")},
                        {QStringLiteral("si"), QStringLiteral("Sí")},
                        {QStringLiteral("no"), QStringLiteral("No")},
                        {QStringLiteral("nobatejat"), QStringLiteral("No batejat")},
                    },
                },
            },
        },
        {
            QStringLiteral("catequesi"),
            QStringLiteral("📋 Catequesi"),
            {
                fieldColumn(QStringLiteral("text_nom"), QStringLiteral("Nom"), 100),
                fieldColumn(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms"), 120),
                ColumnDef{QStringLiteral("Catequesi"), 110, catequesiLabel, true,
                          QStringLiteral("select_catequesi")},
                fieldColumn(QStringLiteral("select_curscatequesi"),
                            QStringLiteral("Curs"), 50),
                ColumnDef{QStringLiteral("Dia"), 90, diaLabel, true,
                          QStringLiteral("select_diacatequesi")},
                fieldColumn(QStringLiteral("select_horacatequesi"),
                            QStringLiteral("Hora"), 70),
                fieldColumn(QStringLiteral("text_catequista"),
                            QStringLiteral("Catequista"), 110),
                fieldColumn(QStringLiteral("text_aula"), QStringLiteral("Aula"), 70),
                ColumnDef{QStringLiteral("Pagat"), 60, pagatLabel, true,
                          QStringLiteral("select_pagat")},
            },
            {
                {
                    QStringLiteral("Catequesi"),
                    QStringLiteral("select_catequesi"),
                    {
                        {QString(), QStringLiteral("Totes")},
                        {QStringLiteral("infants"), QStringLiteral("Infants")},
                        {QStringLiteral("adolescents"), QStringLiteral("Adolescents")},
                        {QStringLiteral("joves"), QStringLiteral("Joves")},
                    },
                },
                {
                    QStringLiteral("Curs"),
                    QStringLiteral("select_curscatequesi"),
                    {
                        {QString(), QStringLiteral("Tots els cursos")},
                        {QStringLiteral("1"), QStringLiteral("Curs 1")},
                        {QStringLiteral("2"), QStringLiteral("Curs 2")},
                        {QStringLiteral("3"), QStringLiteral("Curs 3")},
                    },
                },
                {
                    QStringLiteral("Dia"),
                    QStringLiteral("select_diacatequesi"),
                    {
                        {QString(), QStringLiteral("Tots els dies")},
                        {QStringLiteral("dilluns"), QStringLiteral("Dilluns")},
                        {QStringLiteral("dimarts"), QStringLiteral("Dimarts")},
                        {QStringLiteral("dimecres"), QStringLiteral("Dimecres")},
                        {QStringLiteral("dijous"), QStringLiteral("Dijous")},
                        {QStringLiteral("divendres"), QStringLiteral("Divendres")},
                        {QStringLiteral("dissabte"), QStringLiteral("Dissabte")},
                        {QStringLiteral("diumenge"), QStringLiteral("Diumenge")},
                    },
                },
                {
                    QStringLiteral("Pagat"),
                    QStringLiteral("select_pagat"),
                    {
                        {QString(), QStringLiteral("Pagament: tots")},
                        {QStringLiteral("si"), QStringLiteral("Pagat")},
                        {QStringLiteral("no"), QStringLiteral("Pendent")},
                    },
                },
            },
        },
    };
    return tables;
}

}  // namespace

const QVector<TableDef>& tables()
{
    return buildTables();
}

}  // namespace tablesconfig
