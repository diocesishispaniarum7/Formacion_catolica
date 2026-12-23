#include "xlsx.h"

#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QPair>
#include <QXmlStreamReader>

#include <zlib.h>

#include <algorithm>

namespace xlsx {
namespace {

/* ------------------------------------------------------------------ escriptura */

quint32 crc32(const QByteArray& data)
{
    static quint32 table[256];
    static bool ready = false;
    if (!ready) {
        for (quint32 i = 0; i < 256; ++i) {
            quint32 c = i;
            for (int k = 0; k < 8; ++k) {
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            }
            table[i] = c;
        }
        ready = true;
    }

    quint32 c = 0xFFFFFFFFu;
    for (const char value : data) {
        c = table[(c ^ quint8(value)) & 0xFFu] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

void append16(QByteArray& out, quint16 value)
{
    out.append(char(value & 0xFFu));
    out.append(char((value >> 8) & 0xFFu));
}

void append32(QByteArray& out, quint32 value)
{
    out.append(char(value & 0xFFu));
    out.append(char((value >> 8) & 0xFFu));
    out.append(char((value >> 16) & 0xFFu));
    out.append(char((value >> 24) & 0xFFu));
}

/// ZIP sense compressió (mètode «store»), suficient per a un llibre XLSX.
QByteArray createZip(const QVector<QPair<QByteArray, QByteArray>>& files)
{
    struct Entry {
        QByteArray name;
        QByteArray data;
        quint32 crc = 0;
        quint32 offset = 0;
    };

    const QDateTime now = QDateTime::currentDateTime();
    const quint16 time = quint16((now.time().hour() << 11)
                                 | (now.time().minute() << 5)
                                 | (now.time().second() / 2));
    const quint16 date = quint16(((now.date().year() - 1980) << 9)
                                 | (now.date().month() << 5)
                                 | now.date().day());

    QVector<Entry> entries;
    entries.reserve(files.size());
    QByteArray out;

    for (const auto& file : files) {
        Entry entry;
        entry.name = file.first;
        entry.data = file.second;
        entry.crc = crc32(entry.data);
        entry.offset = quint32(out.size());

        append32(out, 0x04034b50u);
        append16(out, 20);
        append16(out, 0x0800);  // noms en UTF-8
        append16(out, 0);       // sense compressió
        append16(out, time);
        append16(out, date);
        append32(out, entry.crc);
        append32(out, quint32(entry.data.size()));
        append32(out, quint32(entry.data.size()));
        append16(out, quint16(entry.name.size()));
        append16(out, 0);
        out.append(entry.name);
        out.append(entry.data);

        entries.append(entry);
    }

    const quint32 centralStart = quint32(out.size());
    for (const Entry& entry : entries) {
        append32(out, 0x02014b50u);
        append16(out, 20);
        append16(out, 20);
        append16(out, 0x0800);
        append16(out, 0);
        append16(out, time);
        append16(out, date);
        append32(out, entry.crc);
        append32(out, quint32(entry.data.size()));
        append32(out, quint32(entry.data.size()));
        append16(out, quint16(entry.name.size()));
        append16(out, 0);
        append16(out, 0);
        append16(out, 0);
        append16(out, 0);
        append32(out, 0);
        append32(out, entry.offset);
        out.append(entry.name);
    }
    const quint32 centralSize = quint32(out.size()) - centralStart;

    append32(out, 0x06054b50u);
    append16(out, 0);
    append16(out, 0);
    append16(out, quint16(entries.size()));
    append16(out, quint16(entries.size()));
    append32(out, centralSize);
    append32(out, centralStart);
    append16(out, 0);

    return out;
}

QString escapeXml(const QString& text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar character : text) {
        switch (character.unicode()) {
        case '&':
            out += QStringLiteral("&amp;");
            break;
        case '<':
            out += QStringLiteral("&lt;");
            break;
        case '>':
            out += QStringLiteral("&gt;");
            break;
        case '"':
            out += QStringLiteral("&quot;");
            break;
        case '\'':
            out += QStringLiteral("&apos;");
            break;
        default:
            if (character.unicode() >= 0x20 || character == QLatin1Char('\t')
                || character == QLatin1Char('\n')
                || character == QLatin1Char('\r')) {
                out += character;
            }
            break;
        }
    }
    return out;
}

QString columnLetter(int index)
{
    QString letters;
    do {
        letters.prepend(QChar(QLatin1Char('A').unicode() + index % 26));
        index = index / 26 - 1;
    } while (index >= 0);
    return letters;
}

QString rowXml(int number, const QStringList& values, bool header)
{
    QString row = QStringLiteral("<row r=\"%1\">").arg(number);
    for (int column = 0; column < values.size(); ++column) {
        const QString reference = columnLetter(column) + QString::number(number);
        row += QStringLiteral(
                   "<c r=\"%1\" t=\"inlineStr\"%2><is><t xml:space=\"preserve\">%3"
                   "</t></is></c>")
                   .arg(reference,
                        header ? QStringLiteral(" s=\"1\"") : QString(),
                        escapeXml(values.at(column)));
    }
    row += QStringLiteral("</row>");
    return row;
}

QString safeSheetName(const QString& name)
{
    QString out = name;
    out.remove(QLatin1Char('['));
    out.remove(QLatin1Char(']'));
    out.remove(QLatin1Char(':'));
    out.remove(QLatin1Char('*'));
    out.remove(QLatin1Char('?'));
    out.remove(QLatin1Char('/'));
    out.remove(QLatin1Char('\\'));
    out = out.trimmed().left(31);
    return out.isEmpty() ? QStringLiteral("Dades") : out;
}

/* -------------------------------------------------------------------- lectura */

quint16 read16(const QByteArray& data, int offset)
{
    return quint16(quint8(data.at(offset))
                   | (quint16(quint8(data.at(offset + 1))) << 8));
}

quint32 read32(const QByteArray& data, int offset)
{
    return quint32(quint8(data.at(offset)))
           | (quint32(quint8(data.at(offset + 1))) << 8)
           | (quint32(quint8(data.at(offset + 2))) << 16)
           | (quint32(quint8(data.at(offset + 3))) << 24);
}

QByteArray inflateRaw(const QByteArray& input, QString* error)
{
    z_stream stream{};
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) {
        *error = QStringLiteral("No s'ha pogut inicialitzar zlib.");
        return {};
    }

    QByteArray out;
    char buffer[65536];
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(input.constData()));
    stream.avail_in = uInt(input.size());

    for (;;) {
        stream.next_out = reinterpret_cast<Bytef*>(buffer);
        stream.avail_out = uInt(sizeof(buffer));
        const int result = inflate(&stream, Z_NO_FLUSH);
        out.append(buffer, int(sizeof(buffer)) - int(stream.avail_out));

        if (result == Z_STREAM_END) {
            break;
        }
        if (result != Z_OK) {
            inflateEnd(&stream);
            *error = QStringLiteral("El fitxer XLSX conté dades comprimides no vàlides.");
            return {};
        }
    }

    inflateEnd(&stream);
    return out;
}

bool extractEntry(const QByteArray& archive, const QString& entryName,
                  QByteArray* result, QString* error)
{
    if (archive.size() < 22) {
        *error = QStringLiteral("El fitxer és massa petit per ser un XLSX.");
        return false;
    }

    const int searchStart = std::max(0, int(archive.size()) - 65557);
    int eocd = -1;
    for (int i = archive.size() - 22; i >= searchStart; --i) {
        if (quint8(archive.at(i)) == 0x50 && quint8(archive.at(i + 1)) == 0x4b
            && quint8(archive.at(i + 2)) == 0x05 && quint8(archive.at(i + 3)) == 0x06) {
            eocd = i;
            break;
        }
    }
    if (eocd < 0) {
        *error = QStringLiteral("El fitxer no és un ZIP/XLSX vàlid.");
        return false;
    }

    const quint16 entries = read16(archive, eocd + 10);
    const quint32 centralOffset = read32(archive, eocd + 16);
    int position = int(centralOffset);

    for (quint16 i = 0; i < entries; ++i) {
        if (position < 0 || position + 46 > archive.size()
            || read32(archive, position) != 0x02014b50u) {
            *error = QStringLiteral("El directori del fitxer XLSX és incorrecte.");
            return false;
        }

        const quint16 method = read16(archive, position + 10);
        const quint32 compressedSize = read32(archive, position + 20);
        const quint32 uncompressedSize = read32(archive, position + 24);
        const quint16 nameSize = read16(archive, position + 28);
        const quint16 extraSize = read16(archive, position + 30);
        const quint16 commentSize = read16(archive, position + 32);
        const quint32 localOffset = read32(archive, position + 42);

        if (position + 46 + nameSize > archive.size()) {
            *error = QStringLiteral("El directori del fitxer XLSX és incorrecte.");
            return false;
        }
        const QString name = QString::fromUtf8(
            archive.constData() + position + 46, nameSize);

        const int local = int(localOffset);
        if (local < 0 || local + 30 > archive.size()
            || read32(archive, local) != 0x04034b50u) {
            *error = QStringLiteral("Una entrada del fitxer XLSX és incorrecta.");
            return false;
        }
        const quint16 localNameSize = read16(archive, local + 26);
        const quint16 localExtraSize = read16(archive, local + 28);
        const int dataStart = local + 30 + localNameSize + localExtraSize;
        if (dataStart + int(compressedSize) > archive.size()) {
            *error = QStringLiteral("Una entrada del fitxer XLSX és incorrecta.");
            return false;
        }

        if (name == entryName) {
            if (result == nullptr) {
                return true;
            }
            const QByteArray compressed =
                archive.mid(dataStart, int(compressedSize));
            if (method == 0) {
                *result = compressed;
                return true;
            }
            if (method == 8) {
                *result = inflateRaw(compressed, error);
                return error->isEmpty();
            }
            *error = QStringLiteral("Mètode de compressió XLSX no suportat.");
            return false;
        }

        position += 46 + nameSize + extraSize + commentSize;
    }

    *error = QStringLiteral("No s'ha trobat el full de càlcul dins del fitxer.");
    return false;
}

QStringList readSharedStrings(const QByteArray& xmlData)
{
    QStringList strings;
    QXmlStreamReader xml(xmlData);
    QString current;
    bool inside = false;

    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == QLatin1String("si")) {
                current.clear();
                inside = true;
            } else if (inside && xml.name() == QLatin1String("t")) {
                current += xml.readElementText();
            }
        } else if (xml.isEndElement() && xml.name() == QLatin1String("si")) {
            strings.append(current);
            inside = false;
        }
    }
    return strings;
}

int columnIndex(const QString& reference)
{
    int index = 0;
    for (const QChar character : reference) {
        const ushort code = character.toUpper().unicode();
        if (code < 'A' || code > 'Z') {
            break;
        }
        index = index * 26 + int(code - 'A' + 1);
    }
    return index - 1;
}

QVector<QStringList> readRows(const QByteArray& xmlData,
                              const QStringList& sharedStrings)
{
    QVector<QStringList> rows;
    QXmlStreamReader xml(xmlData);

    QStringList row;
    bool inRow = false;
    QString type;
    QString inlineText;
    QString value;
    int column = -1;

    auto flushCell = [&]() {
        if (!inRow) {
            return;
        }
        QString text;
        if (type == QLatin1String("s")) {
            bool ok = false;
            const int index = value.toInt(&ok);
            if (ok && index >= 0 && index < sharedStrings.size()) {
                text = sharedStrings.at(index);
            }
        } else if (type == QLatin1String("inlineStr")) {
            text = inlineText;
        } else {
            text = value;
        }
        while (row.size() <= column) {
            row.append(QString());
        }
        if (column >= 0) {
            row[column] = text;
        }
    };

    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == QLatin1String("row")) {
                row.clear();
                inRow = true;
            } else if (inRow && xml.name() == QLatin1String("c")) {
                const QString reference =
                    xml.attributes().value(QLatin1String("r")).toString();
                type = xml.attributes().value(QLatin1String("t")).toString();
                column = reference.isEmpty() ? row.size() : columnIndex(reference);
                inlineText.clear();
                value.clear();
            } else if (inRow && xml.name() == QLatin1String("v")) {
                value = xml.readElementText();
            } else if (inRow && type == QLatin1String("inlineStr")
                       && xml.name() == QLatin1String("t")) {
                inlineText += xml.readElementText();
            }
        } else if (xml.isEndElement()) {
            if (xml.name() == QLatin1String("c") && inRow) {
                flushCell();
            } else if (xml.name() == QLatin1String("row") && inRow) {
                rows.append(row);
                inRow = false;
            }
        }
    }

    return rows;
}

bool isRowEmpty(const QStringList& row)
{
    for (const QString& cell : row) {
        if (!cell.trimmed().isEmpty()) {
            return false;
        }
    }
    return true;
}

}  // namespace

QByteArray exportSheet(const Sheet& sheet, const QString& sheetName)
{
    QString rows = rowXml(1, sheet.headers, true);
    for (int i = 0; i < sheet.rows.size(); ++i) {
        rows += rowXml(i + 2, sheet.rows.at(i), false);
    }

    const int columnCount = std::max(1, int(sheet.headers.size()));
    QString columns;
    columns += QStringLiteral("<col min=\"1\" max=\"1\" width=\"10\" customWidth=\"1\"/>");
    columns += QStringLiteral("<col min=\"2\" max=\"%1\" width=\"22\" customWidth=\"1\"/>")
                   .arg(std::max(2, columnCount));
    const QString lastCell = columnLetter(columnCount - 1) + QString::number(sheet.rows.size() + 1);

    const QString worksheet =
        QStringLiteral(
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
            "<sheetViews><sheetView workbookViewId=\"0\">"
            "<pane ySplit=\"1\" topLeftCell=\"A2\" activePane=\"bottomLeft\" state=\"frozen\"/>"
            "</sheetView></sheetViews>"
            "<cols>%1</cols>"
            "<sheetData>%2</sheetData>"
            "<autoFilter ref=\"A1:%3\"/>"
            "</worksheet>")
            .arg(columns, rows, lastCell);

    const QByteArray contentTypes = QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package."
        "relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-"
        "officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"application/vnd."
        "openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-"
        "officedocument.spreadsheetml.styles+xml\"/>"
        "</Types>");

    const QByteArray relationships = QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/"
        "relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>");

    const QByteArray workbook =
        QStringLiteral(
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
            "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
            "<sheets><sheet name=\"%1\" sheetId=\"1\" r:id=\"rId1\"/></sheets>"
            "</workbook>")
            .arg(escapeXml(safeSheetName(sheetName)))
            .toUtf8();

    const QByteArray workbookRelationships = QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/"
        "relationships/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/"
        "relationships/styles\" Target=\"styles.xml\"/>"
        "</Relationships>");

    const QByteArray styles = QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
        "<fonts count=\"2\">"
        "<font><sz val=\"11\"/><color theme=\"1\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "<font><b/><sz val=\"11\"/><color theme=\"1\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "</fonts>"
        "<fills count=\"2\"><fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill></fills>"
        "<borders count=\"1\"><border><left/><right/><top/><bottom/><diagonal/></border></borders>"
        "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/>"
        "</cellStyleXfs>"
        "<cellXfs count=\"2\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
        "<xf numFmtId=\"0\" fontId=\"1\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\"/>"
        "</cellXfs>"
        "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
        "</styleSheet>");

    QVector<QPair<QByteArray, QByteArray>> files;
    files.append(qMakePair(QByteArrayLiteral("[Content_Types].xml"), contentTypes));
    files.append(qMakePair(QByteArrayLiteral("_rels/.rels"), relationships));
    files.append(qMakePair(QByteArrayLiteral("xl/workbook.xml"), workbook));
    files.append(qMakePair(QByteArrayLiteral("xl/_rels/workbook.xml.rels"),
                           workbookRelationships));
    files.append(qMakePair(QByteArrayLiteral("xl/styles.xml"), styles));
    files.append(qMakePair(QByteArrayLiteral("xl/worksheets/sheet1.xml"),
                           worksheet.toUtf8()));

    return createZip(files);
}

bool importSheet(const QString& path, Sheet* sheet, QString* error)
{
    error->clear();
    sheet->headers.clear();
    sheet->rows.clear();

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("No s'ha pogut obrir el fitxer: %1")
                     .arg(file.errorString());
        return false;
    }
    const QByteArray archive = file.readAll();

    QString sheetName;
    {
        QString entryError;
        // Preferim sheet1.xml; si no existeix, agafem el primer full.
        if (extractEntry(archive, QStringLiteral("xl/worksheets/sheet1.xml"),
                         nullptr, &entryError)) {
            sheetName = QStringLiteral("xl/worksheets/sheet1.xml");
        }
    }

    QByteArray sheetXml;
    if (!sheetName.isEmpty()) {
        extractEntry(archive, sheetName, &sheetXml, error);
    } else {
        // Recorregut senzill del directori central per trobar un full.
        if (archive.size() < 22) {
            *error = QStringLiteral("El fitxer no és un XLSX vàlid.");
            return false;
        }
        const int searchStart = std::max(0, int(archive.size()) - 65557);
        int eocd = -1;
        for (int i = archive.size() - 22; i >= searchStart; --i) {
            if (quint8(archive.at(i)) == 0x50 && quint8(archive.at(i + 1)) == 0x4b
                && quint8(archive.at(i + 2)) == 0x05
                && quint8(archive.at(i + 3)) == 0x06) {
                eocd = i;
                break;
            }
        }
        if (eocd < 0) {
            *error = QStringLiteral("El fitxer no és un XLSX vàlid.");
            return false;
        }
        const quint16 entries = read16(archive, eocd + 10);
        int position = int(read32(archive, eocd + 16));
        for (quint16 i = 0; i < entries; ++i) {
            if (position + 46 > archive.size()) {
                break;
            }
            const quint16 nameSize = read16(archive, position + 28);
            const quint16 extraSize = read16(archive, position + 30);
            const quint16 commentSize = read16(archive, position + 32);
            const QString name = QString::fromUtf8(
                archive.constData() + position + 46, nameSize);
            if (name.startsWith(QStringLiteral("xl/worksheets/"))
                && name.endsWith(QStringLiteral(".xml"))) {
                sheetName = name;
                break;
            }
            position += 46 + nameSize + extraSize + commentSize;
        }
        if (sheetName.isEmpty()) {
            *error = QStringLiteral("El fitxer no conté cap full de càlcul.");
            return false;
        }
        extractEntry(archive, sheetName, &sheetXml, error);
    }

    QString ignoredError;
    QByteArray sharedXml;
    QStringList sharedStrings;
    if (extractEntry(archive, QStringLiteral("xl/sharedStrings.xml"),
                     &sharedXml, &ignoredError)) {
        sharedStrings = readSharedStrings(sharedXml);
    }

    const QVector<QStringList> rawRows = readRows(sheetXml, sharedStrings);
    int headerIndex = -1;
    for (int i = 0; i < rawRows.size(); ++i) {
        if (!isRowEmpty(rawRows.at(i))) {
            headerIndex = i;
            break;
        }
    }
    if (headerIndex < 0) {
        *error = QStringLiteral("El full de càlcul és buit.");
        return false;
    }

    sheet->headers = rawRows.at(headerIndex);
    while (!sheet->headers.isEmpty()
           && sheet->headers.last().trimmed().isEmpty()) {
        sheet->headers.removeLast();
    }

    for (int i = headerIndex + 1; i < rawRows.size(); ++i) {
        if (isRowEmpty(rawRows.at(i))) {
            continue;
        }
        QStringList row = rawRows.at(i);
        while (row.size() < sheet->headers.size()) {
            row.append(QString());
        }
        sheet->rows.append(row);
    }

    if (sheet->headers.isEmpty()) {
        *error = QStringLiteral("El full de càlcul no té capçaleres.");
        return false;
    }
    return true;
}

}  // namespace xlsx
