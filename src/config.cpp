#include "config.h"

namespace config {
namespace {

FieldDef textField(const QString& id, const QString& label)
{
    return FieldDef{id, label, QStringLiteral("text"), {}};
}

FieldDef selectField(const QString& id, const QString& label,
                     const QVector<FieldOption>& options)
{
    return FieldDef{id, label, QStringLiteral("select"), options};
}

const QVector<SectionDef>& buildSections()
{
    static const QVector<SectionDef> sections = {
        {
            QStringLiteral("📋 DADES PERSONALS"),
            QStringLiteral("#5b6abf"),
            {
                textField(QStringLiteral("text_codi"), QStringLiteral("Codi")),
                textField(QStringLiteral("text_nom"), QStringLiteral("Nom")),
                textField(QStringLiteral("text_cognoms"), QStringLiteral("Cognoms")),
                textField(QStringLiteral("text_carrer"), QStringLiteral("Carrer")),
                textField(QStringLiteral("text_poblacio"), QStringLiteral("Població")),
                textField(QStringLiteral("text_cp"), QStringLiteral("Codi Postal")),
                textField(QStringLiteral("text_mail"), QStringLiteral("Mail")),
                textField(QStringLiteral("text_telcasa"), QStringLiteral("Tel. Casa")),
                textField(QStringLiteral("text_mobil"), QStringLiteral("Mòbil")),
                textField(QStringLiteral("text_llocnaix"), QStringLiteral("Lloc de naixement")),
                textField(QStringLiteral("text_datanaix"),
                          QStringLiteral("Data de naixement (dd/mm/aaaa)")),
            },
        },
        {
            QStringLiteral("👨‍👩‍👧 DADES FAMILIARS"),
            QStringLiteral("#5b6abf"),
            {
                textField(QStringLiteral("text_pare"), QStringLiteral("Pare")),
                textField(QStringLiteral("text_telpare"), QStringLiteral("Tel. Pare")),
                textField(QStringLiteral("text_mare"), QStringLiteral("Mare")),
                textField(QStringLiteral("text_telmare"), QStringLiteral("Tel. Mare")),
                textField(QStringLiteral("text_tutor"), QStringLiteral("Tutor")),
                textField(QStringLiteral("text_teltutor"), QStringLiteral("Tel. Tutor")),
                selectField(QStringLiteral("select_casamentpares"),
                            QStringLiteral("Casament Pares"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("Canonic"), QStringLiteral("Canònic")},
                                {QStringLiteral("Civil"), QStringLiteral("Civil")},
                                {QStringLiteral("Parella de fet"), QStringLiteral("Parella de fet")},
                                {QStringLiteral("No casats"), QStringLiteral("No casats")},
                                {QStringLiteral("Separats"), QStringLiteral("Separats")},
                                {QStringLiteral("Divorciats"), QStringLiteral("Divorciats")},
                                {QStringLiteral("Altre"), QStringLiteral("Altre")},
                            }),
                selectField(QStringLiteral("select_viuamb"), QStringLiteral("Viu amb"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("Parets"), QStringLiteral("Pares")},
                                {QStringLiteral("Pare"), QStringLiteral("Pare")},
                                {QStringLiteral("Mare"), QStringLiteral("Mare")},
                                {QStringLiteral("Tutor"), QStringLiteral("Tutor")},
                            }),
                textField(QStringLiteral("text_totalgermans"),
                          QStringLiteral("Total germans")),
                textField(QStringLiteral("text_llococupa"),
                          QStringLiteral("Lloc que ocupa")),
            },
        },
        {
            QStringLiteral("🏫 DADES ESCOLARS"),
            QStringLiteral("#5b6abf"),
            {
                textField(QStringLiteral("text_collegi"), QStringLiteral("Col·legi")),
                textField(QStringLiteral("text_poblacioescola"),
                          QStringLiteral("Població escola")),
                selectField(QStringLiteral("select_nivellesc"), QStringLiteral("Nivell esc."),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("pri"), QStringLiteral("PRI")},
                                {QStringLiteral("es"), QStringLiteral("ES")},
                                {QStringLiteral("bat"), QStringLiteral("BAT")},
                            }),
                selectField(QStringLiteral("select_religio"), QStringLiteral("Religió"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("si"), QStringLiteral("SÍ")},
                                {QStringLiteral("no"), QStringLiteral("NO")},
                            }),
                selectField(QStringLiteral("select_cursesc"), QStringLiteral("Curs esc."),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("1"), QStringLiteral("1")},
                                {QStringLiteral("2"), QStringLiteral("2")},
                                {QStringLiteral("3"), QStringLiteral("3")},
                                {QStringLiteral("4"), QStringLiteral("4")},
                                {QStringLiteral("5"), QStringLiteral("5")},
                                {QStringLiteral("6"), QStringLiteral("6")},
                            }),
            },
        },
        {
            QStringLiteral("✝️ DADES PARROQUIALS"),
            QStringLiteral("#5b6abf"),
            {
                textField(QStringLiteral("text_llocbapt"),
                          QStringLiteral("Lloc de baptisme")),
                textField(QStringLiteral("text_databapt"),
                          QStringLiteral("Data de baptisme (dd/mm/aaaa)")),
                selectField(QStringLiteral("select_partida"), QStringLiteral("Partida"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("si"), QStringLiteral("SÍ")},
                                {QStringLiteral("no"), QStringLiteral("NO")},
                                {QStringLiteral("nobatejat"), QStringLiteral("NO BATEJAT")},
                            }),
                textField(QStringLiteral("text_diocbapt"),
                          QStringLiteral("Diòcesi baptisme")),
                textField(QStringLiteral("text_tom"), QStringLiteral("Dat. bapt. Tom")),
                textField(QStringLiteral("text_foli"), QStringLiteral("Dat. bapt. Foli")),
                textField(QStringLiteral("text_numero"),
                          QStringLiteral("Dat. bapt. Número")),
                textField(QStringLiteral("text_lloc1acomunio"),
                          QStringLiteral("Lloc 1a Comunió")),
                textField(QStringLiteral("text_anycom"),
                          QStringLiteral("Any 1a Com.")),
                textField(QStringLiteral("text_diacomunio"),
                          QStringLiteral("Dia 1a Comunió (dd/mm/aaaa)")),
                selectField(QStringLiteral("select_hora"),
                            QStringLiteral("Hora Comunió"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("1100"), QStringLiteral("11:00")},
                                {QStringLiteral("1300"), QStringLiteral("13:00")},
                            }),
            },
        },
        {
            QStringLiteral("📋 INSCRIPCIÓ A LA CATEQUESI"),
            QStringLiteral("#5b6abf"),
            {
                selectField(QStringLiteral("select_catequesi"),
                            QStringLiteral("Catequesi de"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("infants"), QStringLiteral("Infants")},
                                {QStringLiteral("adolescents"), QStringLiteral("Adolescents")},
                                {QStringLiteral("joves"), QStringLiteral("Joves")},
                            }),
                selectField(QStringLiteral("select_diacatequesi"), QStringLiteral("Dia"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("dilluns"), QStringLiteral("DILLUNS")},
                                {QStringLiteral("dimarts"), QStringLiteral("DIMARTS")},
                                {QStringLiteral("dimecres"), QStringLiteral("DIMECRES")},
                                {QStringLiteral("dijous"), QStringLiteral("DIJOUS")},
                                {QStringLiteral("divendres"), QStringLiteral("DIVENDRES")},
                                {QStringLiteral("dissabte"), QStringLiteral("DISSABTE")},
                                {QStringLiteral("diumenge"), QStringLiteral("DIUMENGE")},
                            }),
                selectField(QStringLiteral("select_horacatequesi"),
                            QStringLiteral("Hora catequesi"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("16:30"), QStringLiteral("16:30")},
                                {QStringLiteral("17:30"), QStringLiteral("17:30")},
                                {QStringLiteral("18:30"), QStringLiteral("18:30")},
                            }),
                selectField(QStringLiteral("select_curscatequesi"),
                            QStringLiteral("Curs catequesi"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("1"), QStringLiteral("1")},
                                {QStringLiteral("2"), QStringLiteral("2")},
                                {QStringLiteral("3"), QStringLiteral("3")},
                            }),
                selectField(QStringLiteral("select_pagat"), QStringLiteral("Pagat"),
                            {
                                {QStringLiteral("-"), QStringLiteral("-")},
                                {QStringLiteral("si"), QStringLiteral("SÍ")},
                                {QStringLiteral("no"), QStringLiteral("NO")},
                            }),
                textField(QStringLiteral("text_catequista"), QStringLiteral("Catequista")),
                textField(QStringLiteral("text_aula"), QStringLiteral("Aula")),
                textField(QStringLiteral("text_observacions"),
                          QStringLiteral("Observacions")),
            },
        },
    };
    return sections;
}

}  // namespace

const QVector<SectionDef>& sections()
{
    return buildSections();
}

const FieldDef* findField(const QString& id)
{
    for (const SectionDef& section : buildSections()) {
        for (const FieldDef& field : section.fields) {
            if (field.id == id) {
                return &field;
            }
        }
    }
    return nullptr;
}

QStringList allFields()
{
    QStringList fields;
    for (const SectionDef& section : buildSections()) {
        for (const FieldDef& field : section.fields) {
            fields << field.id;
        }
    }
    return fields;
}

}  // namespace config
