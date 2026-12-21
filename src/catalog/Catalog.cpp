#include "Catalog.h"
#include <QString>
#include <algorithm>
#include <random>
#include <tuple>
#include "algorithms/StableSort.h"

static bool validYear(int year) { return year >= 1000 && year <= 9999; }

static bool isBlank(const std::string &value) {
    return QString::fromStdString(" " + value).trimmed().isEmpty();
}

void validate(const StudentRecord &s) {
    if (s.id <= 0) throw InvalidArgumentException("ID должен быть положительным");
    if (isBlank(s.fullName)) throw InvalidArgumentException("Заполните ФИО");
    if (!validYear(s.year)) throw InvalidArgumentException("Год поступления должен быть четырёхзначным");
    if (isBlank(s.group)) throw InvalidArgumentException("Заполните код группы");
}

void validate(const Query &q) {
    if (!validYear(q.year)) throw InvalidArgumentException("Некорректный год");
    if (q.kind == QueryKind::Range && (!validYear(q.lastYear) || q.lastYear < q.year))
        throw InvalidArgumentException("Проверьте границы диапазона лет");
    if (q.kind == QueryKind::Group && isBlank(q.group))
        throw InvalidArgumentException("Введите код группы для поиска");
}

void Catalog::replace(Students rows) {
    const int size = rows.GetSize();
    Positions positions(size);
    for (int i = 0; i < size; ++i)
        positions[i] = i;
    stableSort(positions, [&](int left, int right) {
        return rows[left].id < rows[right].id;
    });

    int firstDuplicate = size;
    for (int i = 1; i < size; ++i) {
        const int position = positions[i];
        if (rows[positions[i - 1]].id == rows[position].id)
            firstDuplicate = std::min(firstDuplicate, position);
    }

    for (int i = 0; i < size; ++i) {
        try {
            validate(rows[i]);
            if (i == firstDuplicate) throw InvalidArgumentException("ID повторяется");
        } catch (const TreeException &error) {
            throw InvalidArgumentException("Запись " + std::to_string(i + 1) + ". " + error.what());
        }
    }
    auto next = make_unq<State>(std::move(rows));
    state_.Swap(next);
}

void Catalog::add(const StudentRecord &s) {
    validate(s);
    Students next(rows());
    next.push_back(s);
    replace(std::move(next));
}

Positions Catalog::search(Method method, const Query &q) const {
    return method == Method::Tree ? state_->tree.search(q) : state_->sorted.search(q);
}

Students generateStudents(int count, bool ordered, unsigned seed) {
    Students rows(count);
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> year(2001, 2026), group(1, 12), name(0, 14), prefix(0, 4);
    const std::string names[] = {"Анна Иванова", "Павел Смирнов", "Ольга Соколова", "Алексей Павлов", "Григорий Семенов",
                             "Михаил Волков", "Мария Кузнецова", "Илья Орлов", "Алена Одинцова", "Наталья Королева",
                             "Гейб Ньюэлл", "Дональд Дак", "Эцио Аудиторе", "Геральт Ривский", "Иван Петров"};
    const std::string prefixes[] = {"ИВТ", "ПИ", "ИБ", "БИ", "ПМИ"};                      
    for (int i = 0; i < count; ++i){
        std::string groupName = QString("%1-%2").arg(QString::fromStdString(prefixes[prefix(random)])).arg(group(random), 3, 10, QChar('0')).toStdString();
        rows[i] = {i + 1, names[name(random)], year(random), groupName};
    }
    if (ordered)
        stableSort(rows, [](const StudentRecord &a, const StudentRecord &b) {
            return std::tie(a.year, a.group) < std::tie(b.year, b.group);
        });
    return rows;
}
