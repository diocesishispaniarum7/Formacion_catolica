#include "appbackend.h"

#include "config.h"
#include "database.h"
#include "i18n.h"
#include "optionsstore.h"
#include "peopletablemodel.h"
#include "tablesconfig.h"
#include "xlsx.h"

#include <QCoreApplication>
#include <QDate>
#include <QFileInfo>
#include <QMetaType>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPair>
#include <QPdfWriter>
#include <QPrintDialog>
#include <QPrinter>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QTextDocument>
#include <QVariant>

#include <algorithm>
#include <exception>

namespace {

const QString kLanguageKey = QStringLiteral("language");

QVariantList sectionsToVariant(const QString& language)
{
    QVariantList sections;
    for (const config::SectionDef& section : config::sections()) {
        QVariantList fields;
        for (const config::FieldDef& field : section.fields) {
            QVariantList options;
            for (const config::FieldOption& option : optionsstore::optionsFor(field)) {
                options.append(QVariantMap{
                    {QStringLiteral("value"), option.value},
                    {QStringLiteral("label"),
                     i18n::tr(language, option.label)},
                });
            }
            fields.append(QVariantMap{
                {QStringLiteral("id"), field.id},
                {QStringLiteral("label"), i18n::tr(language, field.label)},
                {QStringLiteral("type"), field.type},
                {QStringLiteral("options"), options},
            });
        }
        sections.append(QVariantMap{
            {QStringLiteral("title"), i18n::tr(language, section.title)},
            {QStringLiteral("color"), section.color},
            {QStringLiteral("fields"), fields},
        });
    }
    return sections;
}

/// Completa els camps absents amb el valor per defecte del formulari.
QVariantMap withDefaults(const QVariantMap& data)
{
    QVariantMap result;
    for (const config::SectionDef& section : config::sections()) {
        for (const config::FieldDef& field : section.fields) {
            QString value;
            if (!data.contains(field.id) || data.value(field.id).isNull()) {
                const QVector<config::FieldOption> options =
                    optionsstore::optionsFor(field);
                if (field.type == QStringLiteral("select") && !options.isEmpty()) {
                    value = options.first().value;
                }
            } else {
                value = data.value(field.id).toString();
            }
            result.insert(field.id, value);
        }
    }
    return result;
}

QVariantMap failure(const QString& message)
{
    return {
        {QStringLiteral("ok"), false},
        {QStringLiteral("message"), message},
    };
}

QVariantMap success(const QString& message)
{
    return {
        {QStringLiteral("ok"), true},
        {QStringLiteral("message"), message},
    };
}

/// Clau tolerant a accents, majúscules i espais per emparellar capçaleres.
QString normalizedKey(const QString& text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString withoutMarks;
    withoutMarks.reserve(decomposed.size());
    for (const QChar character : decomposed) {
        if (character.category() != QChar::Mark_NonSpacing) {
            withoutMarks.append(character);
        }
    }

    QString cleaned;
    cleaned.reserve(withoutMarks.size());
    for (const QChar character : withoutMarks.toLower()) {
        if (character.isLetterOrNumber() || character.isSpace()) {
            cleaned.append(character);
        }
    }
    return cleaned.simplified();
}

QHash<QString, QString> buildHeaderMap()
{
    QHash<QString, QString> map;
    QSet<QString> ambiguous;

    const auto add = [&map, &ambiguous](const QString& text, const QString& fieldId) {
        const QString key = normalizedKey(text);
        if (key.isEmpty() || ambiguous.contains(key)) {
            return;
        }
        if (map.contains(key) && map.value(key) != fieldId) {
            map.remove(key);
            ambiguous.insert(key);
            return;
        }
        map.insert(key, fieldId);
    };

    add(QStringLiteral("ID"), QStringLiteral("id"));
    for (const config::SectionDef& section : config::sections()) {
        for (const config::FieldDef& field : section.fields) {
            add(field.id, field.id);
            add(field.label, field.id);
            add(i18n::tr(QStringLiteral("ca"), field.label), field.id);
            add(i18n::tr(QStringLiteral("es"), field.label), field.id);
        }
    }

    // Les vistes parcials exporten les capçaleres de les seves columnes.
    for (const TableDef& table : tablesconfig::tables()) {
        for (const ColumnDef& column : table.columns) {
            if (column.field.isEmpty()) {
                continue;
            }
            add(column.header, column.field);
            add(i18n::tr(QStringLiteral("ca"), column.header), column.field);
            add(i18n::tr(QStringLiteral("es"), column.header), column.field);
        }
    }

    return map;
}

QString normalizeImportedValue(const config::FieldDef& field, QString value)
{
    value = value.trimmed();
    if (value.isEmpty()) {
        return value;
    }

    if (field.type == QStringLiteral("select")) {
        const QString valueKey = normalizedKey(value);
        for (const config::FieldOption& option : optionsstore::optionsFor(field)) {
            if (value.compare(option.value, Qt::CaseInsensitive) == 0
                || valueKey == normalizedKey(option.value)
                || valueKey == normalizedKey(option.label)
                || valueKey == normalizedKey(i18n::tr(QStringLiteral("ca"), option.label))
                || valueKey == normalizedKey(i18n::tr(QStringLiteral("es"), option.label))) {
                return option.value;
            }
        }
        return value;
    }

    if (field.id == QStringLiteral("text_datanaix")
        || field.id == QStringLiteral("text_databapt")
        || field.id == QStringLiteral("text_diacomunio")) {
        bool ok = false;
        const double serial = value.toDouble(&ok);
        if (ok && serial >= 1.0 && serial < 80000.0) {
            const QDate date = QDate(1899, 12, 30).addDays(int(serial));
            if (date.isValid()) {
                return date.toString(QStringLiteral("dd/MM/yyyy"));
            }
        }
    }

    return value;
}

QString localPath(const QUrl& url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

QString htmlEscape(const QString& text)
{
    return text.toHtmlEscaped();
}

QString displayValue(const QString& language, const config::FieldDef& field,
                     const QVariantMap& data)
{
    const QString raw = data.value(field.id).toString().trimmed();
    if (raw.isEmpty()) {
        return QString();
    }
    if (field.type == QStringLiteral("select")) {
        for (const config::FieldOption& option : optionsstore::optionsFor(field)) {
            if (option.value == raw) {
                return i18n::tr(language, option.label);
            }
        }
    }
    return raw;
}

QString buildFormHtml(const QString& language, const QVariantMap& data)
{
    const QString title = i18n::tr(language, QStringLiteral("FORMACIÓ CATÒLICA"));
    const QString subtitle = i18n::tr(language,
                                      QStringLiteral("FORMULARI INSCRIPCIÓ DE DADES"));

    QString html;
    html += QStringLiteral("<html><head><meta charset='utf-8'>"
                           "<style>"
                           "body{font-family:'Noto Sans','DejaVu Sans',sans-serif;"
                           "font-size:9pt;color:#1f2a44;margin:0;}"
                           "h1{font-size:16pt;margin:0 0 2px 0;color:#5b6abf;}"
                           "h2{font-size:10pt;margin:0 0 10px 0;color:#555;}"
                           ".section{margin-top:8px;}"
                           ".section-title{background:#5b6abf;color:white;"
                           "font-weight:bold;padding:4px 8px;font-size:9pt;}"
                           "table.fields{width:100%;border-collapse:collapse;}"
                           "table.fields td{border:1px solid #d8deea;padding:4px 6px;"
                           "vertical-align:top;width:25%;}"
                           ".label{font-size:7pt;color:#666;display:block;}"
                           ".value{font-size:9pt;min-height:12px;}"
                           "</style></head><body>");
    html += QStringLiteral("<h1>%1</h1><h2>%2</h2>")
                .arg(htmlEscape(title), htmlEscape(subtitle));

    for (const config::SectionDef& section : config::sections()) {
        html += QStringLiteral("<div class='section'>");
        html += QStringLiteral("<div class='section-title'>%1</div>")
                    .arg(htmlEscape(i18n::tr(language, section.title)));
        html += QStringLiteral("<table class='fields'><tr>");

        const int columns = section.fields.size() >= 9 ? 3 : 2;
        int col = 0;
        for (const config::FieldDef& field : section.fields) {
            if (col == columns) {
                html += QStringLiteral("</tr><tr>");
                col = 0;
            }
            const QString label = i18n::tr(language, field.label);
            const QString value = displayValue(language, field, data);
            html += QStringLiteral(
                        "<td><span class='label'>%1</span>"
                        "<div class='value'>%2</div></td>")
                        .arg(htmlEscape(label),
                             htmlEscape(value).isEmpty()
                                 ? QStringLiteral("&nbsp;")
                                 : htmlEscape(value));
            ++col;
        }
        while (col > 0 && col < columns) {
            html += QStringLiteral("<td>&nbsp;</td>");
            ++col;
        }
        html += QStringLiteral("</tr></table></div>");
    }

    html += QStringLiteral("</body></html>");
    return html;
}

void paintForm(QPagedPaintDevice* device, const QString& language,
               const QVariantMap& data)
{
    QTextDocument doc;
    doc.setHtml(buildFormHtml(language, data));
    // `print` respecta la paginació del dispositiu (A4 horitzontal) i
    // reparteix el contingut entre pàgines si el formulari no hi cap.
    doc.print(device);
}

QPageLayout formPageLayout()
{
    return QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Landscape,
                       QMarginsF(10, 10, 10, 10), QPageLayout::Millimeter);
}

}  // namespace

AppBackend::AppBackend(QObject* parent)
    : QObject(parent)
    , m_language(i18n::defaultLanguage())
{
    QSettings settings;
    m_language =
        i18n::normalize(settings.value(kLanguageKey, m_language).toString());

    for (const TableDef& table : tablesconfig::tables()) {
        auto* model = new PeopleTableModel(table.columns, table.filters, this);
        model->setLanguage(m_language);
        m_models.insert(table.id, model);
    }

    rebuildLocalizedData();
}

QVariantList AppBackend::sections() const
{
    return m_sections;
}

QVariantList AppBackend::tableTabs() const
{
    return m_tableTabs;
}

QVariantMap AppBackend::editValues() const
{
    return m_editValues;
}

int AppBackend::editRecordId() const
{
    return m_editId;
}

QString AppBackend::editTitle() const
{
    if (m_editId < 0) {
        return i18n::tr(m_language, QStringLiteral("Cap registre seleccionat"));
    }
    const QString prefix = i18n::tr(m_language, QStringLiteral("Editant: "));
    const QString name =
        m_editName.isEmpty()
            ? i18n::tr(m_language, QStringLiteral("Registre #%1"))
                  .arg(m_editId)
            : m_editName;
    return prefix + name;
}

QVariantList AppBackend::recordChoices() const
{
    QVariantList choices;
    for (const QVariantMap& record : database::getAll()) {
        const int id = record.value(QStringLiteral("id")).toInt();
        const QString name =
            record.value(QStringLiteral("text_nom")).toString().trimmed();
        const QString surname =
            record.value(QStringLiteral("text_cognoms")).toString().trimmed();
        QString label;
        if (!surname.isEmpty() && !name.isEmpty()) {
            label = surname + QStringLiteral(", ") + name;
        } else {
            label = surname + name;
        }
        if (label.isEmpty()) {
            label = i18n::tr(m_language, QStringLiteral("Registre #%1")).arg(id);
        }
        choices.append(QVariantMap{
            {QStringLiteral("id"), id},
            {QStringLiteral("label"), label},
        });
    }
    return choices;
}

QVariantList AppBackend::selectFields() const
{
    QVariantList fields;
    for (const config::SectionDef& section : config::sections()) {
        for (const config::FieldDef& field : section.fields) {
            if (field.type != QStringLiteral("select")) {
                continue;
            }
            fields.append(QVariantMap{
                {QStringLiteral("id"), field.id},
                {QStringLiteral("label"), i18n::tr(m_language, field.label)},
                {QStringLiteral("customized"), optionsstore::isCustomized(field.id)},
                {QStringLiteral("optionCount"),
                 optionsstore::optionsFor(field).size()},
            });
        }
    }
    return fields;
}

QString AppBackend::language() const
{
    return m_language;
}

void AppBackend::setLanguage(const QString& language)
{
    const QString normalized = i18n::normalize(language);
    if (normalized == m_language) {
        return;
    }

    m_language = normalized;
    QSettings settings;
    settings.setValue(kLanguageKey, m_language);

    for (PeopleTableModel* model : m_models) {
        model->setLanguage(m_language);
    }
    rebuildLocalizedData();

    emit languageChanged();
    emit editTitleChanged();
    emit recordChoicesChanged();
}

QString AppBackend::databasePath() const
{
    return database::path();
}

QString AppBackend::version() const
{
    const QString value = QCoreApplication::applicationVersion();
    return value.isEmpty() ? QStringLiteral("1.0.0") : value;
}

QString AppBackend::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

QString AppBackend::developer() const
{
    return QStringLiteral("Juan Miguel Martin");
}

QString AppBackend::developerEmail() const
{
    return QStringLiteral("diocesis.hispaniarum7@gmail.com");
}

QString AppBackend::tr(const QString& language, const QString& text) const
{
    return i18n::tr(language, text);
}

void AppBackend::rebuildLocalizedData()
{
    m_sections = sectionsToVariant(m_language);

    m_tableTabs.clear();
    for (const TableDef& table : tablesconfig::tables()) {
        m_tableTabs.append(QVariantMap{
            {QStringLiteral("id"), table.id},
            {QStringLiteral("title"), i18n::tr(m_language, table.title)},
            {QStringLiteral("model"),
             QVariant::fromValue<QObject*>(m_models.value(table.id))},
        });
    }

    emit sectionsChanged();
    emit tableTabsChanged();
    emit selectFieldsChanged();
}

void AppBackend::setEditState(int recordId, const QVariantMap& values,
                              const QString& name)
{
    m_editId = recordId;
    m_editValues = values;
    m_editName = name;
    emit editRecordIdChanged();
    emit editValuesChanged();
    emit editTitleChanged();
}

void AppBackend::loadRecord(int recordId)
{
    const QVariantMap record = database::getOne(recordId);
    if (record.isEmpty()) {
        return;
    }

    QVariantMap values;
    for (auto it = record.cbegin(); it != record.cend(); ++it) {
        if (it.key() != QStringLiteral("id")) {
            values.insert(it.key(), it.value().toString());
        }
    }

    const QString name = QStringLiteral("%1 %2")
                             .arg(record.value(QStringLiteral("text_nom")).toString(),
                                  record.value(QStringLiteral("text_cognoms")).toString())
                             .trimmed();

    setEditState(recordId, values, name);
}

QVariantMap AppBackend::createRecord(const QVariantMap& data)
{
    const QString name = data.value(QStringLiteral("text_nom")).toString().trimmed();
    const QString surname =
        data.value(QStringLiteral("text_cognoms")).toString().trimmed();
    if (name.isEmpty() && surname.isEmpty()) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ Cal indicar com a mínim el nom o els cognoms.")));
    }

    try {
        database::create(withDefaults(data));
        refreshAll();
        return success(i18n::tr(
            m_language,
            QStringLiteral("✅ Registre desat correctament!")));
    } catch (const std::exception& error) {
        return failure(i18n::tr(m_language, QStringLiteral("❌ Error en desar: "))
                       + QString::fromUtf8(error.what()));
    }
}

QVariantMap AppBackend::updateRecord(const QVariantMap& data)
{
    if (m_editId < 0) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ No hi ha cap registre seleccionat.")));
    }

    try {
        database::update(m_editId, withDefaults(data));
        refreshAll();
        loadRecord(m_editId);
        return success(i18n::tr(
            m_language,
            QStringLiteral("✅ Registre actualitzat correctament!")));
    } catch (const std::exception& error) {
        return failure(i18n::tr(m_language, QStringLiteral("❌ Error en desar: "))
                       + QString::fromUtf8(error.what()));
    }
}

QVariantMap AppBackend::deleteRecord()
{
    if (m_editId < 0) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ No hi ha cap registre seleccionat.")));
    }

    try {
        database::deleteById(m_editId);
        setEditState(-1, {}, QString());
        refreshAll();
        return success(i18n::tr(
            m_language,
            QStringLiteral("✅ Registre eliminat correctament.")));
    } catch (const std::exception& error) {
        return failure(
            i18n::tr(m_language, QStringLiteral("❌ No s'ha pogut eliminar: "))
            + QString::fromUtf8(error.what()));
    }
}

void AppBackend::refreshAll()
{
    for (PeopleTableModel* model : m_models) {
        model->refresh();
    }
    emit recordChoicesChanged();
}

QVariantList AppBackend::fieldOptions(const QString& fieldId) const
{
    const config::FieldDef* field = config::findField(fieldId);
    if (field == nullptr) {
        return {};
    }

    QVariantList options;
    for (const config::FieldOption& option : optionsstore::optionsFor(*field)) {
        options.append(QVariantMap{
            {QStringLiteral("value"), option.value},
            {QStringLiteral("label"), i18n::tr(m_language, option.label)},
        });
    }
    return options;
}

QVariantMap AppBackend::saveFieldOptions(const QString& fieldId,
                                         const QVariantList& labels)
{
    const config::FieldDef* field = config::findField(fieldId);
    if (field == nullptr || field->type != QStringLiteral("select")) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ Aquest camp no és un desplegable.")));
    }

    const QVector<config::FieldOption> candidates =
        optionsstore::optionsFor(*field);
    QVector<config::FieldOption> options;
    QSet<QString> seen;

    for (const QVariant& value : labels) {
        const QString text = value.toString().trimmed();
        if (text.isEmpty()) {
            continue;
        }

        bool matched = false;
        for (const config::FieldOption& candidate : candidates) {
            if (text.compare(candidate.value, Qt::CaseInsensitive) != 0
                && text.compare(candidate.label, Qt::CaseInsensitive) != 0
                && text.compare(i18n::tr(m_language, candidate.label),
                                Qt::CaseInsensitive) != 0) {
                continue;
            }
            matched = true;
            if (!seen.contains(candidate.value)) {
                options.append(candidate);
                seen.insert(candidate.value);
            }
            break;
        }

        if (!matched && !seen.contains(text)) {
            options.append(config::FieldOption{text, text});
            seen.insert(text);
        }
    }

    if (options.isEmpty()) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ Cal indicar almenys una opció.")));
    }

    optionsstore::save(fieldId, options);
    rebuildLocalizedData();
    for (PeopleTableModel* model : m_models) {
        model->refresh();
    }

    return success(i18n::tr(
        m_language,
        QStringLiteral("✅ Opcions desades correctament.")));
}

QVariantMap AppBackend::resetFieldOptions(const QString& fieldId)
{
    const config::FieldDef* field = config::findField(fieldId);
    if (field == nullptr || field->type != QStringLiteral("select")) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ Aquest camp no és un desplegable.")));
    }

    optionsstore::reset(fieldId);
    rebuildLocalizedData();
    for (PeopleTableModel* model : m_models) {
        model->refresh();
    }

    return success(i18n::tr(
        m_language,
        QStringLiteral("✅ S'han restaurat les opcions per defecte.")));
}

QVariantMap AppBackend::exportTable(const QString& tableId, const QUrl& url)
{
    PeopleTableModel* model = m_models.value(tableId);
    if (model == nullptr) {
        return failure(i18n::tr(
            m_language, QStringLiteral("⚠️ Vista desconeguda.")));
    }

    QString path = localPath(url);
    if (path.isEmpty()) {
        return failure(i18n::tr(
            m_language, QStringLiteral("⚠️ No s'ha indicat cap fitxer.")));
    }
    if (!path.endsWith(QStringLiteral(".xlsx"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".xlsx");
    }

    xlsx::Sheet sheet;
    sheet.headers = model->exportHeaders();
    sheet.rows = model->exportRows();

    QString sheetName = tableId;
    for (const QVariant& tab : m_tableTabs) {
        const QVariantMap data = tab.toMap();
        if (data.value(QStringLiteral("id")).toString() == tableId) {
            sheetName = data.value(QStringLiteral("title")).toString();
            break;
        }
    }

    const QByteArray content = xlsx::exportSheet(sheet, sheetName);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return failure(i18n::tr(m_language,
                                QStringLiteral("❌ No s'ha pogut exportar: "))
                       + file.errorString());
    }
    if (file.write(content) != content.size() || !file.commit()) {
        file.cancelWriting();
        return failure(i18n::tr(m_language,
                                QStringLiteral("❌ No s'ha pogut exportar: "))
                       + file.errorString());
    }

    return success(
        i18n::tr(m_language,
                 QStringLiteral("✅ Exportació completada (%1 registres): %2"))
            .arg(sheet.rows.size())
            .arg(path));
}

QVariantMap AppBackend::importTable(const QString& tableId, const QUrl& url)
{
    if (!m_models.contains(tableId)) {
        return failure(i18n::tr(
            m_language, QStringLiteral("⚠️ Vista desconeguda.")));
    }

    const QString path = localPath(url);
    if (path.isEmpty()) {
        return failure(i18n::tr(
            m_language, QStringLiteral("⚠️ No s'ha indicat cap fitxer.")));
    }

    xlsx::Sheet sheet;
    QString error;
    if (!xlsx::importSheet(path, &sheet, &error)) {
        return failure(i18n::tr(m_language,
                                QStringLiteral("❌ No s'ha pogut importar: "))
                       + error);
    }

    const QHash<QString, QString> headerMap = buildHeaderMap();
    QVector<QPair<int, QString>> columns;
    for (int i = 0; i < sheet.headers.size(); ++i) {
        const QString field = headerMap.value(normalizedKey(sheet.headers.at(i)));
        if (!field.isEmpty()) {
            columns.append(qMakePair(i, field));
        }
    }

    if (columns.isEmpty()) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("❌ Cap columna reconeguda al fitxer Excel.")));
    }

    int created = 0;
    int updated = 0;
    int skipped = 0;

    try {
        for (const QStringList& row : sheet.rows) {
            QVariantMap data;
            for (const auto& column : columns) {
                if (column.first >= row.size()) {
                    continue;
                }
                QString value = row.at(column.first).trimmed();
                if (const config::FieldDef* field = config::findField(column.second)) {
                    value = normalizeImportedValue(*field, value);
                }
                data.insert(column.second, value);
            }

            const bool empty = std::all_of(
                data.cbegin(), data.cend(),
                [](const QVariant& value) {
                    return value.toString().trimmed().isEmpty();
                });
            if (empty) {
                ++skipped;
                continue;
            }

            const QString name = data.value(QStringLiteral("text_nom")).toString();
            const QString surname =
                data.value(QStringLiteral("text_cognoms")).toString();
            if (name.trimmed().isEmpty() && surname.trimmed().isEmpty()) {
                ++skipped;
                continue;
            }

            int targetId = -1;
            if (data.contains(QStringLiteral("id"))) {
                bool ok = false;
                const int id = data.value(QStringLiteral("id")).toInt(&ok);
                if (ok && id > 0) {
                    targetId = id;
                }
            }

            QVariantMap existing;
            if (targetId > 0) {
                existing = database::getOne(targetId);
            }
            if (existing.isEmpty()) {
                const QString code =
                    data.value(QStringLiteral("text_codi")).toString().trimmed();
                if (!code.isEmpty()) {
                    for (const QVariantMap& record : database::getAll()) {
                        if (record.value(QStringLiteral("text_codi"))
                                .toString()
                                .trimmed()
                            == code) {
                            existing = record;
                            targetId = record.value(QStringLiteral("id")).toInt();
                            break;
                        }
                    }
                }
            }

            if (!existing.isEmpty()) {
                QVariantMap merged = existing;
                for (auto it = data.cbegin(); it != data.cend(); ++it) {
                    if (it.key() != QStringLiteral("id")) {
                        merged.insert(it.key(), it.value());
                    }
                }
                database::update(targetId, withDefaults(merged));
                ++updated;
            } else {
                data.remove(QStringLiteral("id"));
                database::create(withDefaults(data));
                ++created;
            }
        }
    } catch (const std::exception& exception) {
        refreshAll();
        return failure(i18n::tr(m_language,
                                QStringLiteral("❌ No s'ha pogut importar: "))
                       + QString::fromUtf8(exception.what()));
    }

    refreshAll();

    if (created + updated == 0) {
        return failure(i18n::tr(
            m_language,
            QStringLiteral("⚠️ El fitxer no conté cap fila de dades vàlida.")));
    }

    return success(
        i18n::tr(m_language,
                 QStringLiteral("✅ Importació completada: %1 creats, "
                                "%2 actualitzats, %3 omesos."))
            .arg(created)
            .arg(updated)
            .arg(skipped));
}


QVariantMap AppBackend::exportFormPdf(const QVariantMap& data, const QUrl& url)
{
    QString path = localPath(url);
    if (path.isEmpty()) {
        return failure(i18n::tr(m_language,
                                QStringLiteral("⚠️ No s'ha indicat cap fitxer.")));
    }
    if (!path.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".pdf");
    }

    QPdfWriter writer(path);
    writer.setPageLayout(formPageLayout());
    writer.setResolution(300);
    writer.setTitle(i18n::tr(m_language, QStringLiteral("FORMACIÓ CATÒLICA")));
    paintForm(&writer, m_language, data);

    return success(i18n::tr(m_language,
                            QStringLiteral("✅ PDF generat correctament: %1"))
                       .arg(path));
}

QVariantMap AppBackend::printForm(const QVariantMap& data)
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setPageLayout(formPageLayout());

    QPrintDialog dialog(&printer);
    dialog.setWindowTitle(
        i18n::tr(m_language, QStringLiteral("Imprimir formulari")));
    if (dialog.exec() != QDialog::Accepted) {
        return failure(i18n::tr(m_language,
                                QStringLiteral("⚠️ Impressió cancel·lada.")));
    }

    paintForm(&printer, m_language, data);
    return success(i18n::tr(m_language,
                            QStringLiteral("✅ Formulari enviat a la impressora.")));
}

