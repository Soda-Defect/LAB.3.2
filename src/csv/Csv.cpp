#include "Csv.h"
#include <QFile>
#include <QSaveFile>
#include <QStringList>
#include <utility>

static const QByteArray header = "id;full_name;admission_year;group_code";

static std::string context(int record) {
    return record == 0 ? "Заголовок CSV. " : "Запись " + std::to_string(record) + ". ";
}

static QByteArray encode(const std::string &text) {
    QByteArray value = QByteArray::fromStdString(text);
    if (value.contains(';') || value.contains('"') || value.contains('\n') || value.contains('\r')) {
        value.replace("\"", "\"\"");
        value = '"' + value + '"';
    }
    return value;
}

void saveBytes(const QString &fileName, const QByteArray &bytes) {
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        throw OperationException(file.errorString().toStdString());
}

void saveCatalog(const Catalog &catalog, const QString &fileName) {
    QByteArray csv("\xEF\xBB\xBF");
    csv += header + "\r\n";
    const auto &rows = catalog.rows();
    for (int i = 0; i < rows.GetSize(); ++i) {
        const auto &s = rows[i];
        csv += QByteArray::number(s.id) + ';' + encode(s.fullName) + ';' +
               QByteArray::number(s.year) + ';' + encode(s.group) + "\r\n";
    }
    saveBytes(fileName, csv);
}

static int number(const QString &text, int record, const char *field) {
    bool ok = false;
    int value = text.toInt(&ok);
    if (!ok || text.isEmpty() || std::any_of(text.cbegin(), text.cend(), [](QChar c) {
            return c < QChar('0') || c > QChar('9');
        }))
        throw ParseException(context(record) + "Некорректное поле " + field);
    return value;
}

class CatalogReader {
    Students rows_;
    QStringList fields_;
    QByteArray field_;
    int record_ = 0;
    enum class Mode { Plain, Quoted, AfterQuote };
    Mode mode_ = Mode::Plain;

    void finishField() {
        const QByteArray input = ' ' + field_;
        auto text = QString::fromUtf8(input.constData(), input.size()).mid(1);
        if (text.toUtf8() != field_) throw ParseException(context(record_) + "Некорректный UTF-8");
        fields_.append(text);
        field_.clear();
        mode_ = Mode::Plain;
    }

    void finishRecord() {
        finishField();
        if (record_ == 0) {
            if (fields_ != QString::fromLatin1(header).split(';'))
                throw ParseException("Ожидается заголовок " + header.toStdString());
        } else {
            if (fields_.size() != 4) throw ParseException(context(record_) + "Ожидаются четыре поля");
            if (fields_[2].size() != 4) throw ParseException(context(record_) + "Год должен содержать четыре цифры");
            rows_.push_back({number(fields_[0], record_, "ID"), fields_[1].toStdString(),
                             number(fields_[2], record_, "год"), fields_[3].toStdString()});
        }
        fields_.clear();
        ++record_;
    }

public:
    Students read(const QByteArray &bytes) {
        auto pos = bytes.startsWith("\xef\xbb\xbf") ? qsizetype(3) : qsizetype(0);
        bool pending = false;
        for (; pos < bytes.size(); ++pos) {
            char c = bytes.at(pos);
            pending = true;
            if (mode_ == Mode::Quoted) {
                if (c == '"') mode_ = Mode::AfterQuote;
                else field_ += c;
            } else if (c == ';') {
                finishField();
            } else if (c == '\r' || c == '\n') {
                if (c == '\r' && pos + 1 < bytes.size() && bytes.at(pos + 1) == '\n') ++pos;
                finishRecord();
                pending = false;
            } else if (c == '"') {
                if (mode_ == Mode::AfterQuote) field_ += '"';
                else if (!field_.isEmpty()) throw ParseException(context(record_) + "Лишняя кавычка");
                mode_ = Mode::Quoted;
            } else {
                if (mode_ == Mode::AfterQuote) throw ParseException(context(record_) + "Символ после кавычки");
                field_ += c;
            }
        }
        if (mode_ == Mode::Quoted) throw ParseException(context(record_) + "Незакрытые кавычки");
        if (pending) finishRecord();
        if (record_ == 0) throw ParseException("Отсутствует заголовок CSV");
        return std::move(rows_);
    }
};

void loadCatalog(Catalog &catalog, const QString &fileName) {
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) throw OperationException(file.errorString().toStdString());
    auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) throw OperationException(file.errorString().toStdString());
    catalog.replace(CatalogReader{}.read(bytes));
}
