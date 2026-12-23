#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class PeopleTableModel;

/// Backend principal exposat a QML com a context property `backend`.
///
/// Agrupa els models de totes les taules i les operacions de consulta,
/// creació, actualització i eliminació de registres. La interfície QML
/// no parla mai directament amb SQLite.
class AppBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList sections READ sections NOTIFY sectionsChanged)
    Q_PROPERTY(QVariantList tableTabs READ tableTabs NOTIFY tableTabsChanged)
    Q_PROPERTY(QVariantMap editValues READ editValues NOTIFY editValuesChanged)
    Q_PROPERTY(int editRecordId READ editRecordId NOTIFY editRecordIdChanged)
    Q_PROPERTY(QString editTitle READ editTitle NOTIFY editTitleChanged)
    Q_PROPERTY(QVariantList recordChoices READ recordChoices NOTIFY recordChoicesChanged)
    Q_PROPERTY(QVariantList selectFields READ selectFields NOTIFY selectFieldsChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString databasePath READ databasePath CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString developer READ developer CONSTANT)
    Q_PROPERTY(QString developerEmail READ developerEmail CONSTANT)

public:
    explicit AppBackend(QObject* parent = nullptr);

    QVariantList sections() const;
    QVariantList tableTabs() const;
    QVariantMap editValues() const;
    int editRecordId() const;
    QString editTitle() const;
    QVariantList recordChoices() const;
    QVariantList selectFields() const;
    QString language() const;
    void setLanguage(const QString& language);

    QString databasePath() const;
    QString version() const;
    QString qtVersion() const;
    QString developer() const;
    QString developerEmail() const;

    /// Tradueix un text a l'idioma indicat. QML hi passa sempre
    /// `backend.language` perquè els bindings es tornin a avaluar en
    /// canviar la configuració.
    Q_INVOKABLE QString tr(const QString& language, const QString& text) const;

    Q_INVOKABLE void loadRecord(int recordId);
    Q_INVOKABLE QVariantMap createRecord(const QVariantMap& data);
    Q_INVOKABLE QVariantMap updateRecord(const QVariantMap& data);
    Q_INVOKABLE QVariantMap deleteRecord();
    Q_INVOKABLE void refreshAll();

    /// Opcions efectives d'un desplegable, amb les etiquetes traduïdes.
    Q_INVOKABLE QVariantList fieldOptions(const QString& fieldId) const;

    /// Desa les etiquetes editades d'un desplegable. Les opcions que
    /// coincideixen amb les existents conserven el seu valor intern.
    Q_INVOKABLE QVariantMap saveFieldOptions(const QString& fieldId,
                                             const QVariantList& labels);

    /// Restaura les opcions de fàbrica del desplegable.
    Q_INVOKABLE QVariantMap resetFieldOptions(const QString& fieldId);

    /// Exporta les files visibles d'una vista a un fitxer XLSX.
    Q_INVOKABLE QVariantMap exportTable(const QString& tableId, const QUrl& url);

    /// Importa un fitxer XLSX a la base de dades. Les files amb un `id` o un
    /// `text_codi` existent s'actualitzen; la resta es creen.
    Q_INVOKABLE QVariantMap importTable(const QString& tableId, const QUrl& url);

    /// Exporta el formulari (dades passades) a un PDF A4 horitzontal.
    Q_INVOKABLE QVariantMap exportFormPdf(const QVariantMap& data,
                                          const QUrl& url);

    /// Imprimeix el formulari (dades passades) en format A4 horitzontal.
    Q_INVOKABLE QVariantMap printForm(const QVariantMap& data);

signals:
    void editValuesChanged();
    void editRecordIdChanged();
    void editTitleChanged();
    void recordChoicesChanged();
    void selectFieldsChanged();
    void languageChanged();
    void sectionsChanged();
    void tableTabsChanged();

private:
    void rebuildLocalizedData();
    void setEditState(int recordId, const QVariantMap& values,
                      const QString& title);

    QHash<QString, PeopleTableModel*> m_models;
    QVariantList m_sections;
    QVariantList m_tableTabs;
    int m_editId = -1;
    QVariantMap m_editValues;
    QString m_editName;
    QString m_language;
};
