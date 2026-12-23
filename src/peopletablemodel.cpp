#include "peopletablemodel.h"

#include "config.h"
#include "database.h"
#include "i18n.h"

PeopleTableModel::PeopleTableModel(const QVector<ColumnDef>& columns,
                                   const QVector<FilterDef>& filters,
                                   QObject* parent)
    : QAbstractListModel(parent)
    , m_columns(columns)
    , m_filters(filters)
{
    for (const FilterDef& filter : m_filters) {
        m_filterValues.insert(filter.field, QString());
    }
    refresh();
}

int PeopleTableModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_rows.size();
}

QVariant PeopleTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case RowDataRole:
        return row.data;
    case RecordIdRole:
        return row.id;
    default:
        return {};
    }
}

QHash<int, QByteArray> PeopleTableModel::roleNames() const
{
    return {
        {RowDataRole, QByteArrayLiteral("rowData")},
        {RecordIdRole, QByteArrayLiteral("recordId")},
    };
}

QVariantList PeopleTableModel::columns() const
{
    QVariantList result;
    for (const ColumnDef& column : m_columns) {
        result.append(QVariantMap{
            {QStringLiteral("header"), i18n::tr(m_language, column.header)},
            {QStringLiteral("width"), column.width},
        });
    }
    return result;
}

QVariantList PeopleTableModel::filters() const
{
    QVariantList result;
    for (const FilterDef& filter : m_filters) {
        QVariantList values;
        for (const FilterOption& option : filter.values) {
            values.append(QVariantMap{
                {QStringLiteral("value"), option.value},
                {QStringLiteral("label"), i18n::tr(m_language, option.label)},
            });
        }
        result.append(QVariantMap{
            {QStringLiteral("label"), i18n::tr(m_language, filter.label)},
            {QStringLiteral("field"), filter.field},
            {QStringLiteral("values"), values},
        });
    }
    return result;
}

int PeopleTableModel::count() const
{
    return m_rows.size();
}

QStringList PeopleTableModel::exportHeaders() const
{
    QStringList headers;
    headers.reserve(m_columns.size() + 1);

    bool hasId = false;
    for (const ColumnDef& column : m_columns) {
        if (column.field == QStringLiteral("id")) {
            hasId = true;
            break;
        }
    }
    if (!hasId) {
        headers << QStringLiteral("ID");
    }

    for (const ColumnDef& column : m_columns) {
        QString header = column.header;
        if (column.field == QStringLiteral("id")) {
            header = QStringLiteral("ID");
        } else if (!column.field.isEmpty()) {
            if (const config::FieldDef* field = config::findField(column.field)) {
                header = field->label;
            }
        }
        headers << i18n::tr(m_language, header);
    }
    return headers;
}

QVector<QStringList> PeopleTableModel::exportRows() const
{
    bool hasId = false;
    for (const ColumnDef& column : m_columns) {
        if (column.field == QStringLiteral("id")) {
            hasId = true;
            break;
        }
    }

    QVector<QStringList> rows;
    rows.reserve(m_rows.size());
    for (const Row& row : m_rows) {
        QStringList values;
        values.reserve(m_columns.size() + 1);
        if (!hasId) {
            values << QString::number(row.id);
        }
        for (int i = 0; i < m_columns.size(); ++i) {
            values << row.data.value(QStringLiteral("c%1").arg(i)).toString();
        }
        rows.append(values);
    }
    return rows;
}

void PeopleTableModel::setSearch(const QString& text)
{
    const QString normalized = text.trimmed();
    if (normalized == m_search) {
        return;
    }
    m_search = normalized;
    refresh();
}

void PeopleTableModel::setFilter(const QString& field, const QString& value)
{
    auto it = m_filterValues.find(field);
    if (it == m_filterValues.end()) {
        return;
    }
    if (it.value() == value) {
        return;
    }
    it.value() = value;
    refresh();
}

void PeopleTableModel::setLanguage(const QString& language)
{
    const QString normalized = i18n::normalize(language);
    if (normalized == m_language) {
        return;
    }
    m_language = normalized;
    emit columnsChanged();
    emit filtersChanged();
    refresh();
}

void PeopleTableModel::refresh()
{
    QVector<QVariantMap> rows = database::getAll(m_search);

    for (auto it = m_filterValues.cbegin(); it != m_filterValues.cend(); ++it) {
        if (it.value().isEmpty()) {
            continue;
        }
        QVector<QVariantMap> filtered;
        filtered.reserve(rows.size());
        for (const QVariantMap& row : rows) {
            if (row.value(it.key()).toString() == it.value()) {
                filtered.append(row);
            }
        }
        rows = filtered;
    }

    beginResetModel();
    m_rows.clear();
    m_rows.reserve(rows.size());
    for (const QVariantMap& row : rows) {
        QVariantMap visible;
        for (int i = 0; i < m_columns.size(); ++i) {
            const ColumnDef& column = m_columns.at(i);
            QString value = column.text(row);
            if (column.localize) {
                value = i18n::tr(m_language, value);
            }
            visible.insert(QStringLiteral("c%1").arg(i), value);
        }
        m_rows.append(Row{row.value(QStringLiteral("id")).toInt(), visible});
    }
    endResetModel();

    emit countChanged();
}
