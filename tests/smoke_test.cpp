// Prova d'integració del projecte C++:
//   - backend i base de dades (cerca, filtres, CRUD)
//   - arrencada real de Main.qml, navegació des de la pàgina d'inici
//   - canvi d'idioma espanyol/català i persistència de la selecció

#include "appbackend.h"
#include "database.h"
#include "peopletablemodel.h"
#include "xlsx.h"

#include <QCoreApplication>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSValue>
#include <QKeyEvent>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStringList>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QVariant>
#include <QtDebug>

#include <cstdio>

namespace {

int g_failures = 0;

void check(const QString& label, bool ok, const QString& detail = QString())
{
    std::printf("%s %s", ok ? "OK  " : "FAIL", qPrintable(label));
    if (!detail.isEmpty()) {
        std::printf(" | %s", qPrintable(detail));
    }
    std::printf("\n");
    std::fflush(stdout);
    if (!ok) {
        ++g_failures;
    }
}

QVariantMap toMap(const QVariant& value)
{
    if (value.metaType() == QMetaType::fromType<QJSValue>()) {
        return value.value<QJSValue>().toVariant().toMap();
    }
    return value.toMap();
}

QQuickItem* itemByName(QQuickItem* root, const QString& name)
{
    if (root == nullptr) {
        return nullptr;
    }
    if (root->objectName() == name) {
        return root;
    }
    for (QQuickItem* child : root->childItems()) {
        if (QQuickItem* found = itemByName(child, name)) {
            return found;
        }
    }
    return nullptr;
}

void collectByClass(QQuickItem* root, const QString& classPart,
                    QVector<QQuickItem*>& out, bool visibleOnly)
{
    if (root == nullptr) {
        return;
    }
    if (QString::fromLatin1(root->metaObject()->className()).contains(classPart)
        && (!visibleOnly || root->isVisible())) {
        out.append(root);
    }
    for (QQuickItem* child : root->childItems()) {
        collectByClass(child, classPart, out, visibleOnly);
    }
}

QQuickItem* formField(QQuickItem* form, const QString& fieldId)
{
    QVector<QQuickItem*> fields;
    collectByClass(form, QStringLiteral("FormField"), fields, true);
    for (QQuickItem* field : fields) {
        if (toMap(field->property("fieldData"))
                .value(QStringLiteral("id")).toString()
            == fieldId) {
            return field;
        }
    }
    return nullptr;
}

QQuickItem* firstVisible(QQuickItem* root, const QString& classPart)
{
    QVector<QQuickItem*> items;
    collectByClass(root, classPart, items, true);
    return items.isEmpty() ? nullptr : items.first();
}

QQuickItem* tablePage(QQuickItem* content, const QString& id)
{
    return itemByName(content, QStringLiteral("tablePage_") + id);
}

QString tableCount(QQuickItem* page)
{
    QQuickItem* list = itemByName(page, QStringLiteral("tableList"));
    return list ? QString::number(list->property("count").toInt())
                : QStringLiteral("<sense taula>");
}

void typeText(QQuickWindow* window, const QString& text)
{
    for (const QChar& character : text) {
        const int key = character.unicode();
        QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, QString(character));
        QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, QString(character));
        QCoreApplication::sendEvent(window, &press);
        QCoreApplication::sendEvent(window, &release);
    }
}

void seedDatabase()
{
    const QVector<QVariantMap> records = {
        {
            {QStringLiteral("text_nom"), QStringLiteral("Nom0")},
            {QStringLiteral("text_cognoms"), QStringLiteral("Cognom0")},
            {QStringLiteral("text_codi"), QStringLiteral("C0")},
            {QStringLiteral("select_nivellesc"), QStringLiteral("pri")},
            {QStringLiteral("select_cursesc"), QStringLiteral("1")},
            {QStringLiteral("select_catequesi"), QStringLiteral("infants")},
            {QStringLiteral("select_pagat"), QStringLiteral("si")},
            {QStringLiteral("select_diacatequesi"), QStringLiteral("dilluns")},
        },
        {
            {QStringLiteral("text_nom"), QStringLiteral("Nom1")},
            {QStringLiteral("text_cognoms"), QStringLiteral("Cognom1")},
            {QStringLiteral("text_codi"), QStringLiteral("C1")},
            {QStringLiteral("select_nivellesc"), QStringLiteral("es")},
            {QStringLiteral("select_cursesc"), QStringLiteral("2")},
            {QStringLiteral("select_catequesi"), QStringLiteral("infants")},
            {QStringLiteral("select_pagat"), QStringLiteral("no")},
            {QStringLiteral("select_diacatequesi"), QStringLiteral("dilluns")},
        },
        {
            {QStringLiteral("text_nom"), QStringLiteral("Nom2")},
            {QStringLiteral("text_cognoms"), QStringLiteral("Cognom2")},
            {QStringLiteral("text_codi"), QStringLiteral("C2")},
            {QStringLiteral("select_nivellesc"), QStringLiteral("bat")},
            {QStringLiteral("select_cursesc"), QStringLiteral("3")},
            {QStringLiteral("select_catequesi"), QStringLiteral("infants")},
            {QStringLiteral("select_pagat"), QStringLiteral("si")},
            {QStringLiteral("select_diacatequesi"), QStringLiteral("dilluns")},
        },
    };

    for (const QVariantMap& record : records) {
        database::create(record);
    }
}

void checkModelFields()
{
    const QVariantMap data = {
        {QStringLiteral("text_nom"), QStringLiteral("Prova")},
        {QStringLiteral("text_cognoms"), QStringLiteral("Camps model")},
        {QStringLiteral("text_telcasa"), QStringLiteral("977000000")},
        {QStringLiteral("text_databapt"), QStringLiteral("01/02/2020")},
        {QStringLiteral("text_anycom"), QStringLiteral("2021")},
        {QStringLiteral("text_diacomunio"), QStringLiteral("02/05/2021")},
        {QStringLiteral("text_observacions"), QStringLiteral("Observació de prova")},
    };
    const int id = database::create(data);
    const QVariantMap stored = database::getOne(id);
    check(QStringLiteral("camp Tel. Casa desat"),
          stored.value(QStringLiteral("text_telcasa")).toString()
              == QStringLiteral("977000000"),
          stored.value(QStringLiteral("text_telcasa")).toString());
    check(QStringLiteral("camp Data Bapt. desat"),
          stored.value(QStringLiteral("text_databapt")).toString()
              == QStringLiteral("01/02/2020"),
          stored.value(QStringLiteral("text_databapt")).toString());
    check(QStringLiteral("camp Any 1a Comunió desat"),
          stored.value(QStringLiteral("text_anycom")).toString()
              == QStringLiteral("2021"),
          stored.value(QStringLiteral("text_anycom")).toString());
    check(QStringLiteral("camp Dia 1a Comunió desat"),
          stored.value(QStringLiteral("text_diacomunio")).toString()
              == QStringLiteral("02/05/2021"),
          stored.value(QStringLiteral("text_diacomunio")).toString());
    check(QStringLiteral("camp Observacions desat"),
          stored.value(QStringLiteral("text_observacions")).toString()
              == QStringLiteral("Observació de prova"),
          stored.value(QStringLiteral("text_observacions")).toString());
    database::deleteById(id);
}

QString sectionTitle(const AppBackend& backend, int index)
{
    const QVariantList sections = backend.sections();
    if (index < 0 || index >= sections.size()) {
        return QString();
    }
    return sections.at(index).toMap().value(QStringLiteral("title")).toString();
}

QString tableTitle(const AppBackend& backend, int index)
{
    const QVariantList tabs = backend.tableTabs();
    if (index < 0 || index >= tabs.size()) {
        return QString();
    }
    return tabs.at(index).toMap().value(QStringLiteral("title")).toString();
}

void runChecks(QApplication& app, QQuickWindow* window, AppBackend& backend,
               const QStringList& warnings)
{
    QQuickItem* content = window->contentItem();
    QQuickItem* home = itemByName(content, QStringLiteral("homePage"));
    check(QStringLiteral("pàgina d'inici present"), home != nullptr);
    if (home == nullptr) {
        return;
    }

    check(QStringLiteral("8 botons de vistes"),
          home->property("menuCount").toInt() == 8,
          QString::number(home->property("menuCount").toInt()));

    check(QStringLiteral("formulari d'inscripció present"),
          itemByName(content, QStringLiteral("newRecordForm")) != nullptr);
    check(QStringLiteral("botó Exportar PDF al formulari"),
          itemByName(content, QStringLiteral("exportFormPdfButton")) != nullptr);
    check(QStringLiteral("botó Imprimir A4 al formulari"),
          itemByName(content, QStringLiteral("printFormButton")) != nullptr);

    QQuickItem* homeTitle = itemByName(content, QStringLiteral("homeTitle"));
    check(QStringLiteral("títol FORMACIÓN CATÓLICA"),
          homeTitle != nullptr
              && homeTitle->property("text").toString()
                     == QStringLiteral("FORMACIÓN CATÓLICA"),
          homeTitle ? homeTitle->property("text").toString()
                    : QStringLiteral("<sense títol>"));
    QQuickItem* homeSubtitle = itemByName(content, QStringLiteral("homeSubtitle"));
    check(QStringLiteral("ròtol VISTAS DEL PROGRAMA"),
          homeSubtitle != nullptr
              && homeSubtitle->property("text").toString()
                     == QStringLiteral("VISTAS DEL PROGRAMA"),
          homeSubtitle ? homeSubtitle->property("text").toString()
                       : QStringLiteral("<sense ròtol>"));

    QQuickItem* jesusImage = itemByName(content, QStringLiteral("homeJesusImage"));
    check(QStringLiteral("imatge del cap de Jesús a la capçalera"),
          jesusImage != nullptr
              && jesusImage->property("source").toUrl().toString().endsWith(
                     QStringLiteral("cabeza_jesus.png")),
          jesusImage ? jesusImage->property("source").toUrl().toString()
                     : QStringLiteral("<sense imatge>"));

    QQuickItem* spiritImage = itemByName(content, QStringLiteral("homeSpiritImage"));
    check(QStringLiteral("imatge de l'Esperit Sant sota les vistes"),
          spiritImage != nullptr
              && spiritImage->property("source").toUrl().toString().endsWith(
                     QStringLiteral("espiritu_santo.png")),
          spiritImage ? spiritImage->property("source").toUrl().toString()
                      : QStringLiteral("<sense imatge>"));

    QObject* appHeader = window->findChild<QObject*>(QStringLiteral("appHeader"));
    check(QStringLiteral("capçalera redundant oculta a l'inici"),
          appHeader != nullptr
              && !appHeader->property("visible").toBool());

    const QStringList expectedButtons = {
        QStringLiteral("FORMULARIO INSCRIPCIÓN DE DATOS"),
        QStringLiteral("BASE DE DATOS COMPLETA"),
        QStringLiteral("DATOS PERSONALES"),
        QStringLiteral("DATOS FAMILIARES"),
        QStringLiteral("DATOS ESCOLARES"),
        QStringLiteral("DATOS PARROQUIALES"),
        QStringLiteral("INSCRIPCIÓN A LA CATEQUESIS"),
        QStringLiteral("ACTUALIZACIÓN DE DATOS"),
    };
    for (int i = 0; i < expectedButtons.size(); ++i) {
        QQuickItem* button = itemByName(
            content, QStringLiteral("homeMenuButton_%1").arg(i));
        check(QStringLiteral("botó %1").arg(i + 1),
              button != nullptr
                  && button->property("text").toString() == expectedButtons.at(i),
              button ? button->property("text").toString()
                     : QStringLiteral("<sense botó>"));
    }

    check(QStringLiteral("idioma per defecte espanyol"),
          backend.language() == QStringLiteral("es"), backend.language());
    check(QStringLiteral("títol de la finestra"),
          window->title() == QStringLiteral("FORMACIÓN CATÓLICA"), window->title());
    check(QStringLiteral("seccions traduïdes a l'espanyol"),
          sectionTitle(backend, 0) == QStringLiteral("📋 DATOS PERSONALES"),
          sectionTitle(backend, 0));
    check(QStringLiteral("taules traduïdes a l'espanyol"),
          tableTitle(backend, 0) == QStringLiteral("🗂️ Base de datos completa"),
          tableTitle(backend, 0));
    check(QStringLiteral("personals és la segona vista"),
          tableTitle(backend, 1) == QStringLiteral("👤 Personales"),
          tableTitle(backend, 1));

    // ---------- Vista BASE DE DATOS COMPLETA ----------
    check(QStringLiteral("emetre pageRequested(table:completa)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("table:completa"))));
    app.processEvents();

    QQuickItem* completa = tablePage(content, QStringLiteral("completa"));
    check(QStringLiteral("taula Base de dades completa carregada"),
          completa != nullptr);
    if (completa != nullptr) {
        check(QStringLiteral("3 registres a la vista completa"),
              tableCount(completa) == "3", tableCount(completa));

        QObject* completeModel =
            completa->property("tableModel").value<QObject*>();
        const int columnCount = completeModel
                                    ? completeModel->property("columns")
                                          .toList()
                                          .size()
                                    : -1;
        check(QStringLiteral("una columna per cada camp del model (45)"),
              columnCount == 45, QString::number(columnCount));

        QStringList completeHeaders;
        if (completeModel != nullptr) {
            for (const QVariant& value :
                 completeModel->property("columns").toList()) {
                completeHeaders << value.toMap()
                                       .value(QStringLiteral("header"))
                                       .toString();
            }
        }
        check(QStringLiteral("primera columna ID"),
              completeHeaders.value(0) == QStringLiteral("ID"),
              completeHeaders.value(0));
        check(QStringLiteral("columna Tel. Casa al model"),
              completeHeaders.value(7) == QStringLiteral("TEL. CASA"),
              completeHeaders.value(7));
        check(QStringLiteral("columna Data Bapt. al model"),
              completeHeaders.value(27) == QStringLiteral("FECHA BAUT."),
              completeHeaders.value(27));
        check(QStringLiteral("columna Observacions al final"),
              completeHeaders.value(44) == QStringLiteral("OBSERVACIONES"),
              completeHeaders.value(44));

        // Exportació completa a Excel.
        QTemporaryDir exportDir;
        const QString exportPath =
            exportDir.filePath(QStringLiteral("completa.xlsx"));
        const QVariantMap exported = backend.exportTable(
            QStringLiteral("completa"), QUrl::fromLocalFile(exportPath));
        check(QStringLiteral("exportació XLSX correcta"),
              exported.value(QStringLiteral("ok")).toBool(),
              exported.value(QStringLiteral("message")).toString());
        check(QStringLiteral("fitxer XLSX creat"),
              QFileInfo::exists(exportPath)
                  && QFileInfo(exportPath).size() > 0,
              exportPath);

        xlsx::Sheet reread;
        QString readError;
        const bool readOk = xlsx::importSheet(exportPath, &reread, &readError);
        check(QStringLiteral("XLSX exportat es pot llegir"), readOk, readError);
        if (readOk) {
            check(QStringLiteral("XLSX amb 45 capçaleres"),
                  reread.headers.size() == 45,
                  QString::number(reread.headers.size()));
            check(QStringLiteral("XLSX amb 3 files"),
                  reread.rows.size() == 3,
                  QString::number(reread.rows.size()));
        }

        // Importació del mateix fitxer: actualitza les 3 files existents.
        const QVariantMap imported = backend.importTable(
            QStringLiteral("completa"), QUrl::fromLocalFile(exportPath));
        check(QStringLiteral("importació XLSX correcta"),
              imported.value(QStringLiteral("ok")).toBool(),
              imported.value(QStringLiteral("message")).toString());
        check(QStringLiteral("importació actualitza sense duplicar"),
              imported.value(QStringLiteral("message")).toString().contains(
                  QStringLiteral("3 actualizados")),
              imported.value(QStringLiteral("message")).toString());
        check(QStringLiteral("la base de dades manté 3 registres"),
              database::getAll().size() == 3,
              QString::number(database::getAll().size()));

        // Exportació d'una vista parcial: afegeix la columna ID encara que
        // la taula no la mostri, per poder reimportar sense duplicats.
        const QString partialPath =
            exportDir.filePath(QStringLiteral("personals.xlsx"));
        const QVariantMap partialExport = backend.exportTable(
            QStringLiteral("personals"), QUrl::fromLocalFile(partialPath));
        check(QStringLiteral("exportació d'una vista parcial"),
              partialExport.value(QStringLiteral("ok")).toBool(),
              partialExport.value(QStringLiteral("message")).toString());

        xlsx::Sheet partialSheet;
        QString partialError;
        if (xlsx::importSheet(partialPath, &partialSheet, &partialError)) {
            check(QStringLiteral("vista parcial amb columna ID"),
                  !partialSheet.headers.isEmpty()
                      && partialSheet.headers.first() == QStringLiteral("ID"),
                  partialSheet.headers.isEmpty()
                      ? QStringLiteral("<sense capçaleres>")
                      : partialSheet.headers.first());
            const QVariantMap partialImport = backend.importTable(
                QStringLiteral("personals"),
                QUrl::fromLocalFile(partialPath));
            check(QStringLiteral("reimportació parcial sense duplicats"),
                  partialImport.value(QStringLiteral("ok")).toBool()
                      && partialImport.value(QStringLiteral("message"))
                             .toString()
                             .contains(QStringLiteral("3 actualizados")),
                  partialImport.value(QStringLiteral("message")).toString());
            check(QStringLiteral("la reimportació no crea registres"),
                  database::getAll().size() == 3,
                  QString::number(database::getAll().size()));
        } else {
            check(QStringLiteral("lectura de la vista parcial exportada"),
                  false, partialError);
        }
    }

    // ---------- Obrir una taula des de la pàgina d'inici ----------
    check(QStringLiteral("emetre pageRequested(table:personals)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("table:personals"))));
    app.processEvents();

    QQuickItem* personals = tablePage(content, QStringLiteral("personals"));
    check(QStringLiteral("taula Personals carregada"), personals != nullptr);
    check(QStringLiteral("capçalera visible fora de l'inici"),
          appHeader != nullptr && appHeader->property("visible").toBool());
    if (personals != nullptr) {
        check(QStringLiteral("3 registres inicials"), tableCount(personals) == "3",
              tableCount(personals));

        QQuickItem* search = itemByName(personals, QStringLiteral("searchField"));
        check(QStringLiteral("camp de cerca present"), search != nullptr);
        if (search != nullptr) {
            search->setProperty("text", QStringLiteral("Nom1"));
            app.processEvents();
            check(QStringLiteral("cerca filtra files"), tableCount(personals) == "1",
                  tableCount(personals));
            search->setProperty("text", QString());
            app.processEvents();
            check(QStringLiteral("netejar cerca restaura files"),
                  tableCount(personals) == "3", tableCount(personals));
        }
    }

    // ---------- Filtres ----------
    check(QStringLiteral("emetre pageRequested(table:escolars)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("table:escolars"))));
    app.processEvents();

    QQuickItem* escolars = tablePage(content, QStringLiteral("escolars"));
    check(QStringLiteral("taula Escolars carregada"), escolars != nullptr);
    if (escolars != nullptr) {
        QVector<QQuickItem*> filters;
        collectByClass(escolars, QStringLiteral("ComboBox"), filters, true);
        check(QStringLiteral("2 filtres a Escolars"), filters.size() == 2,
              QString::number(filters.size()));
        if (filters.size() >= 1) {
            QQuickItem* nivell = filters.first();
            nivell->setProperty("currentIndex", 1);
            QMetaObject::invokeMethod(nivell, "activated", Q_ARG(int, 1));
            app.processEvents();
            check(QStringLiteral("filtre Nivell=PRI"), tableCount(escolars) == "1",
                  tableCount(escolars));

            nivell->setProperty("currentIndex", 0);
            QMetaObject::invokeMethod(nivell, "activated", Q_ARG(int, 0));
            app.processEvents();
            check(QStringLiteral("treure filtre Nivell"), tableCount(escolars) == "3",
                  tableCount(escolars));
        }
    }

    // ---------- Actualització directa des de la pàgina d'inici ----------
    check(QStringLiteral("emetre pageRequested(edit)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("edit"))));
    app.processEvents();

    QQuickItem* selector = itemByName(content, QStringLiteral("editRecordSelector"));
    check(QStringLiteral("selector de registre present"), selector != nullptr);
    if (selector != nullptr) {
        check(QStringLiteral("selector amb 3 registres"),
              selector->property("count").toInt() == 3,
              QString::number(selector->property("count").toInt()));
    }
    check(QStringLiteral("llista de registres per actualitzar"),
          backend.recordChoices().size() == 3,
          QString::number(backend.recordChoices().size()));

    // ---------- Escriptura real i alta ----------
    check(QStringLiteral("emetre pageRequested(new)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("new"))));
    app.processEvents();

    QQuickItem* newPage = itemByName(content, QStringLiteral("newPage"));
    QQuickItem* newForm = itemByName(content, QStringLiteral("newRecordForm"));
    check(QStringLiteral("formulari de nou registre present"),
          newPage != nullptr && newForm != nullptr);

    if (newPage != nullptr && newForm != nullptr) {
        QQuickItem* field = formField(newForm, QStringLiteral("text_nom"));
        check(QStringLiteral("camp Nom present"), field != nullptr);
        if (field != nullptr) {
            QQuickItem* input = firstVisible(field, QStringLiteral("TextField"));
            check(QStringLiteral("camp de text del Nom present"), input != nullptr);
            if (input != nullptr) {
                input->forceActiveFocus();
                app.processEvents();
                typeText(window, QStringLiteral("Anna"));

                check(QStringLiteral("escriptura actualitza el camp"),
                      input->property("text").toString() == QStringLiteral("Anna"),
                      input->property("text").toString());
                check(QStringLiteral("escriptura actualitza currentValues"),
                      toMap(newForm->property("currentValues"))
                              .value(QStringLiteral("text_nom")).toString()
                          == QStringLiteral("Anna"),
                      toMap(newForm->property("currentValues"))
                          .value(QStringLiteral("text_nom")).toString());
            }
        }

        check(QStringLiteral("cridar save()"),
              QMetaObject::invokeMethod(newPage, "save"));
        app.processEvents();

        int annaCount = 0;
        for (const QVariantMap& row : database::getAll()) {
            if (row.value(QStringLiteral("text_nom")).toString()
                == QStringLiteral("Anna")) {
                ++annaCount;
            }
        }
        check(QStringLiteral("desar crea el registre"), annaCount == 1,
              QString::number(annaCount));
        check(QStringLiteral("missatge d'èxit"),
              newPage->property("message").toString().startsWith(
                  QStringLiteral("✅")),
              newPage->property("message").toString());
        check(QStringLiteral("formulari net després de desar"),
              toMap(newForm->property("currentValues"))
                  .value(QStringLiteral("text_nom")).toString()
                  .isEmpty());
    }

    // ---------- Obrir edició des d'una taula ----------
    check(QStringLiteral("emetre pageRequested(table:personals)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("table:personals"))));
    app.processEvents();

    const int firstId = database::getAll().first().value(QStringLiteral("id")).toInt();
    const QVariantMap firstRecord = database::getOne(firstId);

    personals = tablePage(content, QStringLiteral("personals"));
    if (personals != nullptr) {
        check(QStringLiteral("emetre editRequested"),
              QMetaObject::invokeMethod(personals, "editRequested",
                                        Q_ARG(int, firstId)));
        app.processEvents();
    }

    check(QStringLiteral("pàgina Editar activa"),
          window->property("currentPage").toInt() == 8,
          QString::number(window->property("currentPage").toInt()));
    check(QStringLiteral("títol d'edició"),
          backend.editTitle().startsWith(QStringLiteral("Editando:")),
          backend.editTitle());

    QQuickItem* editForm = itemByName(content, QStringLiteral("editRecordForm"));
    check(QStringLiteral("formulari d'edició carregat"),
          editForm != nullptr
              && toMap(editForm->property("currentValues"))
                         .value(QStringLiteral("text_nom")).toString()
                     == firstRecord.value(QStringLiteral("text_nom")).toString(),
          editForm ? toMap(editForm->property("currentValues"))
                         .value(QStringLiteral("text_nom")).toString()
                   : QStringLiteral("<sense formulari>"));

    // ---------- Diàleg d'eliminació ----------
    QObject* dialog = window->findChild<QObject*>(QStringLiteral("confirmDeleteDialog"));
    check(QStringLiteral("diàleg d'eliminació existeix"), dialog != nullptr);
    if (dialog != nullptr) {
        QMetaObject::invokeMethod(dialog, "open");
        app.processEvents();
        QMetaObject::invokeMethod(dialog, "accept");
        app.processEvents();

        check(QStringLiteral("registre eliminat"), database::getOne(firstId).isEmpty());
        check(QStringLiteral("edició neta després d'eliminar"),
              backend.editRecordId() == -1);

        QQuickItem* editPage = itemByName(content, QStringLiteral("editPage"));
        check(QStringLiteral("missatge d'eliminació"),
              editPage != nullptr
                  && editPage->property("message").toString().startsWith(
                         QStringLiteral("✅")),
              editPage ? editPage->property("message").toString()
                       : QStringLiteral("<sense pàgina>"));
    }

    // ---------- Refresc en tornar a una taula ----------
    database::create({
        {QStringLiteral("text_nom"), QStringLiteral("Nou")},
        {QStringLiteral("text_cognoms"), QStringLiteral("Extern")},
    });
    check(QStringLiteral("emetre pageRequested(table:personals)"),
          QMetaObject::invokeMethod(home, "pageRequested",
                                    Q_ARG(QString, QStringLiteral("table:personals"))));
    app.processEvents();

    personals = tablePage(content, QStringLiteral("personals"));
    check(QStringLiteral("refresc en obrir la vista"),
          personals != nullptr && tableCount(personals) == "4", tableCount(personals));
    check(QStringLiteral("llista d'actualització refrescada"),
          backend.recordChoices().size() == 4,
          QString::number(backend.recordChoices().size()));

    // ---------- Configuració d'idioma ----------
    QObject* settings = window->findChild<QObject*>(QStringLiteral("settingsDialog"));
    check(QStringLiteral("diàleg de configuració existeix"), settings != nullptr);

    QObject* catalanButton =
        window->findChild<QObject*>(QStringLiteral("languageCaButton"));
    check(QStringLiteral("botó de català existeix"), catalanButton != nullptr);
    if (catalanButton != nullptr) {
        QMetaObject::invokeMethod(catalanButton, "clicked");
        app.processEvents();

        check(QStringLiteral("idioma canviat a català"),
              backend.language() == QStringLiteral("ca"), backend.language());
        check(QStringLiteral("títol en català"),
              homeTitle != nullptr
                  && homeTitle->property("text").toString()
                         == QStringLiteral("FORMACIÓ CATÒLICA"),
              homeTitle ? homeTitle->property("text").toString()
                        : QStringLiteral("<sense títol>"));
        check(QStringLiteral("títol de finestra en català"),
              window->title() == QStringLiteral("FORMACIÓ CATÒLICA"),
              window->title());
        check(QStringLiteral("seccions en català"),
              sectionTitle(backend, 0) == QStringLiteral("📋 DADES PERSONALS"),
              sectionTitle(backend, 0));
        check(QStringLiteral("taules en català"),
              tableTitle(backend, 0) == QStringLiteral("🗂️ Base de dades completa"),
              tableTitle(backend, 0));

        QSettings stored;
        check(QStringLiteral("idioma desat a la configuració"),
              stored.value(QStringLiteral("language")).toString()
                  == QStringLiteral("ca"),
              stored.value(QStringLiteral("language")).toString());

        AppBackend reloaded;
        check(QStringLiteral("idioma recuperat en reiniciar"),
              reloaded.language() == QStringLiteral("ca"),
              reloaded.language());
    }

    QObject* spanishButton =
        window->findChild<QObject*>(QStringLiteral("languageEsButton"));
    check(QStringLiteral("botó d'espanyol existeix"), spanishButton != nullptr);
    if (spanishButton != nullptr) {
        QMetaObject::invokeMethod(spanishButton, "clicked");
        app.processEvents();

        check(QStringLiteral("idioma tornat a espanyol"),
              backend.language() == QStringLiteral("es"), backend.language());
        check(QStringLiteral("títol en espanyol"),
              homeTitle != nullptr
                  && homeTitle->property("text").toString()
                         == QStringLiteral("FORMACIÓN CATÓLICA"),
              homeTitle ? homeTitle->property("text").toString()
                        : QStringLiteral("<sense títol>"));
        check(QStringLiteral("títol de finestra en espanyol"),
              window->title() == QStringLiteral("FORMACIÓN CATÓLICA"),
              window->title());
    }

    // ---------- Desplegables configurables ----------
    const QVariantList selectFields = backend.selectFields();
    check(QStringLiteral("llista de desplegables present"),
          !selectFields.isEmpty(),
          QString::number(selectFields.size()));

    QVariantMap hourEntry;
    for (const QVariant& value : selectFields) {
        const QVariantMap entry = value.toMap();
        if (entry.value(QStringLiteral("id")).toString()
            == QStringLiteral("select_horacatequesi")) {
            hourEntry = entry;
            break;
        }
    }
    check(QStringLiteral("desplegable Hora de catequesi present"),
          !hourEntry.isEmpty(),
          hourEntry.value(QStringLiteral("label")).toString());

    if (!hourEntry.isEmpty()) {
        const QString hourId = QStringLiteral("select_horacatequesi");
        const int before = backend.fieldOptions(hourId).size();
        check(QStringLiteral("opcions inicials del desplegable"),
              before > 0, QString::number(before));

        const QVariantMap saved = backend.saveFieldOptions(
            hourId, {QStringLiteral("Prova A"), QStringLiteral("Prova B")});
        check(QStringLiteral("desar opcions del desplegable"),
              saved.value(QStringLiteral("ok")).toBool(),
              saved.value(QStringLiteral("message")).toString());
        check(QStringLiteral("dues opcions personalitzades"),
              backend.fieldOptions(hourId).size() == 2,
              QString::number(backend.fieldOptions(hourId).size()));

        bool customized = false;
        for (const QVariant& value : backend.selectFields()) {
            const QVariantMap entry = value.toMap();
            if (entry.value(QStringLiteral("id")).toString() == hourId) {
                customized =
                    entry.value(QStringLiteral("customized")).toBool();
                break;
            }
        }
        check(QStringLiteral("desplegable marcat com a personalitzat"),
              customized);

        const QVariantMap restored = backend.resetFieldOptions(hourId);
        check(QStringLiteral("restaurar opcions per defecte"),
              restored.value(QStringLiteral("ok")).toBool(),
              restored.value(QStringLiteral("message")).toString());
        check(QStringLiteral("opcions per defecte recuperades"),
              backend.fieldOptions(hourId).size() == before,
              QString::number(backend.fieldOptions(hourId).size()));
    }

    // ---------- Acerca de ----------
    QObject* aboutDialog =
        window->findChild<QObject*>(QStringLiteral("aboutDialog"));
    check(QStringLiteral("diàleg Acerca de existeix"), aboutDialog != nullptr);
    if (aboutDialog != nullptr) {
        check(QStringLiteral("títol ACERCA DE"),
              aboutDialog->property("title").toString()
                  == QStringLiteral("ACERCA DE"),
              aboutDialog->property("title").toString());
        QMetaObject::invokeMethod(aboutDialog, "open");
        app.processEvents();
        check(QStringLiteral("diàleg Acerca de s'obre"),
              aboutDialog->property("visible").toBool());
        QMetaObject::invokeMethod(aboutDialog, "close");
        app.processEvents();
    }
    QObject* selectDialog =
        window->findChild<QObject*>(QStringLiteral("selectOptionsDialog"));
    check(QStringLiteral("diàleg de desplegables existeix"),
          selectDialog != nullptr);
    if (selectDialog != nullptr) {
        QMetaObject::invokeMethod(selectDialog, "open");
        app.processEvents();
        check(QStringLiteral("diàleg de desplegables s'obre"),
              selectDialog->property("visible").toBool());
        check(QStringLiteral("camp seleccionat al diàleg"),
              !selectDialog->property("currentFieldId").toString().isEmpty(),
              selectDialog->property("currentFieldId").toString());
        QMetaObject::invokeMethod(selectDialog, "close");
        app.processEvents();
    }
    check(QStringLiteral("botons de configuració presents"),
          window->findChild<QObject*>(QStringLiteral("aboutButton")) != nullptr
              && window->findChild<QObject*>(
                     QStringLiteral("selectOptionsButton"))
                     != nullptr);

    // ---------- Avisos QML ----------
    check(QStringLiteral("cap avís QML"), warnings.isEmpty(),
          warnings.join(QStringLiteral(" | ")));
    for (const QString& warning : warnings) {
        std::printf("  WARNING: %s\n", qPrintable(warning));
    }
}

}  // namespace

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");

    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        std::printf("FAIL no s'ha pogut crear el directori temporal\n");
        return 1;
    }
    const QString dbPath = tempDir.filePath(QStringLiteral("catequesi_cpp_test.db"));
    qputenv("CATEQUESI_DB", dbPath.toLocal8Bit());

    QCoreApplication::setOrganizationName(QStringLiteral("CatholicFormationTest"));
    QCoreApplication::setApplicationName(QStringLiteral("catholic-formation-test"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       tempDir.path());

    QApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    try {
        database::init();
    } catch (const std::exception& error) {
        std::printf("FAIL no s'ha pogut inicialitzar la base de dades: %s\n",
                    error.what());
        return 1;
    }
    seedDatabase();
    checkModelFields();

    AppBackend backend;

    const QString pdfPath = tempDir.filePath(QStringLiteral("formulari.pdf"));
    QVariantMap pdfData;
    pdfData.insert(QStringLiteral("text_nom"), QStringLiteral("Prova"));
    const QVariantMap pdfResult =
        backend.exportFormPdf(pdfData, QUrl::fromLocalFile(pdfPath));
    QFile pdfFile(pdfPath);
    QByteArray pdfHeader;
    if (pdfFile.open(QIODevice::ReadOnly)) {
        pdfHeader = pdfFile.read(5);
    }
    check(QStringLiteral("exportar formulari a PDF A4 horitzontal"),
          pdfResult.value(QStringLiteral("ok")).toBool()
              && pdfHeader == QByteArray("%PDF-"),
          pdfResult.value(QStringLiteral("message")).toString());

    QQmlApplicationEngine engine;
    QStringList warnings;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
                     [&warnings](const QList<QQmlError>& list) {
                         for (const QQmlError& error : list) {
                             warnings.append(error.toString());
                         }
                     });
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.load(QUrl::fromLocalFile(
        QStringLiteral(FORMACION_QML_DIR "/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL no s'ha pogut carregar Main.qml\n");
        return 1;
    }

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (window == nullptr) {
        std::printf("FAIL l'objecte arrel no és una finestra\n");
        return 1;
    }

    QTimer::singleShot(600, &app, [&]() {
        runChecks(app, window, backend, warnings);
        std::printf("\nRESULTAT: %s\n", g_failures == 0 ? "OK" : "FALLIDES");
        std::fflush(stdout);
        app.quit();
    });

    app.exec();
    return g_failures == 0 ? 0 : 1;
}
