#include "Catalog.h"
#include <QSet>
#include <random>
#include <tuple>
#include "algorithms/StableSort.h"

static bool validYear(int year) { return year >= 1000 && year <= 9999; }

void validate(const StudentRecord &s) {
    if (s.id <= 0) throw InvalidArgumentException("ID должен быть положительным");
    if (s.fullName.trimmed().isEmpty()) throw InvalidArgumentException("Заполните ФИО");
    if (!validYear(s.year)) throw InvalidArgumentException("Год поступления должен быть четырёхзначным");
    if (s.group.trimmed().isEmpty()) throw InvalidArgumentException("Заполните код группы");
}

void validate(const Query &q) {
    if (!validYear(q.year)) throw InvalidArgumentException("Некорректный год");
    if (q.kind == QueryKind::Range && (!validYear(q.lastYear) || q.lastYear < q.year))
        throw InvalidArgumentException("Проверьте границы диапазона лет");
    if (q.kind == QueryKind::Group && q.group.trimmed().isEmpty())
        throw InvalidArgumentException("Введите код группы для поиска");
}

void Catalog::replace(Students rows) {
    QSet<int> ids;
    for (int i = 0; i < rows.GetSize(); ++i) {
        try {
            validate(rows[i]);
            if (ids.contains(rows[i].id)) throw InvalidArgumentException("ID повторяется");
            ids.insert(rows[i].id);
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
    std::uniform_int_distribution<int> year(2015, 2026), group(1, 12), name(0, 5);
    const QString names[] = {"Анна Иванова", "Павел Смирнов", "Ольга Соколова",
                             "Михаил Волков", "Мария Кузнецова", "Илья Орлов"};
    for (int i = 0; i < count; ++i)
        rows[i] = {i + 1, names[name(random)], year(random),
                   QString("ИВТ-%1").arg(group(random), 2, 10, QChar('0'))};
    if (ordered)
        stableSort(rows, [](const StudentRecord &a, const StudentRecord &b) {
            return std::tie(a.year, a.group) < std::tie(b.year, b.group);
        });
    return rows;
}
