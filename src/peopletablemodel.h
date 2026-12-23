#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "tablesconfig.h"

/// Model d'una taula de consulta (una pestanya).
///
/// Exposa a QML els rols `rowData` (mapa c0..cN) i `recordId`, a més de
/// les propietats `columns`, `filters` i `count`, i els mètodes
/// `setSearch()` i `setFilter()`.
class PeopleTableModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QVariantList columns READ columns NOTIFY columnsChanged)
    Q_PROPERTY(QVariantList filters READ filters NOTIFY filtersChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        RowDataRole = Qt::UserRole + 1,
        RecordIdRole,
    };

    PeopleTableModel(const QVector<ColumnDef>& columns,
                     const QVector<FilterDef>& filters,
                     QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index,
                  int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QVariantList columns() const;
    QVariantList filters() const;
    int count() const;

    /// Capçaleres estables (etiqueta del camp) i files visibles per exportar.
    QStringList exportHeaders() const;
    QVector<QStringList> exportRows() const;

    Q_INVOKABLE void setSearch(const QString& text);
    Q_INVOKABLE void setFilter(const QString& field, const QString& value);

    void setLanguage(const QString& language);
    void refresh();

signals:
    void countChanged();
    void columnsChanged();
    void filtersChanged();

private:
    struct Row {
        int id;
        QVariantMap data;
    };

    QVector<ColumnDef> m_columns;
    QVector<FilterDef> m_filters;
    QHash<QString, QString> m_filterValues;
    QString m_search;
    QString m_language = QStringLiteral("ca");
    QVector<Row> m_rows;
};
