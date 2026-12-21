#include "StudentsModel.h"
#include <QStringList>

StudentsModel::StudentsModel(const Catalog &catalog, bool all, QObject *parent)
    : QAbstractTableModel(parent), catalog_(catalog), all_(all) { refresh(); }

void StudentsModel::refresh(Positions found) {
    beginResetModel();
    found_ = std::move(found);
    count_ = all_ ? catalog_.rows().GetSize() : found_.GetSize();
    endResetModel();
}
int StudentsModel::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : count_; }
int StudentsModel::columnCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : 4; }

QVariant StudentsModel::data(const QModelIndex &index, int role) const {
    if (role != Qt::DisplayRole || !index.isValid() || index.row() >= count_) return {};
    int position = all_ ? index.row() : found_[index.row()];
    if (position >= catalog_.rows().GetSize()) return {};
    const auto &s = catalog_.rows()[position];
    switch (index.column()) {
    case 0: return s.id;
    case 1: return QString::fromStdString(" " + s.fullName).mid(1);
    case 2: return s.year;
    case 3: return QString::fromStdString(" " + s.group).mid(1);
    default: return {};
    }
}
QVariant StudentsModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        static const QStringList labels{"ID", "ФИО", "Год поступления", "Группа"};
        return labels.value(section);
    }
    return QAbstractTableModel::headerData(section, orientation, role);
}
