#include "optionsstore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

namespace optionsstore {
namespace {

const QString kKeyPrefix = QStringLiteral("selectOptions/");

QString keyFor(const QString& fieldId)
{
    return kKeyPrefix + fieldId;
}

QVector<config::FieldOption> readStored(const QString& fieldId)
{
    QVector<config::FieldOption> options;
    QSettings settings;
    const QString json = settings.value(keyFor(fieldId)).toString();
    if (json.isEmpty()) {
        return options;
    }

    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8());
    if (!document.isArray()) {
        return options;
    }

    for (const QJsonValue& value : document.array()) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject object = value.toObject();
        config::FieldOption option;
        option.value = object.value(QStringLiteral("value")).toString();
        option.label = object.value(QStringLiteral("label")).toString();
        if (!option.label.trimmed().isEmpty()) {
            if (option.value.isEmpty()) {
                option.value = option.label;
            }
            options.append(option);
        }
    }
    return options;
}

}  // namespace

QVector<config::FieldOption> optionsFor(const config::FieldDef& field)
{
    if (field.type != QStringLiteral("select")) {
        return {};
    }
    const QVector<config::FieldOption> stored = readStored(field.id);
    if (!stored.isEmpty()) {
        return stored;
    }
    return field.options;
}

bool isCustomized(const QString& fieldId)
{
    QSettings settings;
    return settings.contains(keyFor(fieldId));
}

void save(const QString& fieldId, const QVector<config::FieldOption>& options)
{
    if (options.isEmpty()) {
        reset(fieldId);
        return;
    }

    QJsonArray array;
    for (const config::FieldOption& option : options) {
        array.append(QJsonObject{
            {QStringLiteral("value"), option.value},
            {QStringLiteral("label"), option.label},
        });
    }

    QSettings settings;
    settings.setValue(keyFor(fieldId),
                      QString::fromUtf8(
                          QJsonDocument(array).toJson(QJsonDocument::Compact)));
}

void reset(const QString& fieldId)
{
    QSettings settings;
    settings.remove(keyFor(fieldId));
}

}  // namespace optionsstore
