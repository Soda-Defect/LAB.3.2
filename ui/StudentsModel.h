#ifndef STUDENTSMODEL_H
#define STUDENTSMODEL_H

#include <QAbstractTableModel>
#include "catalog/Catalog.h"

class StudentsModel final : public QAbstractTableModel {
    const Catalog &catalog_;
    bool all_;
    int count_ = 0;
    Positions found_;
public:
    StudentsModel(const Catalog &catalog, bool all, QObject *parent);
    void refresh(Positions found = {});
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
};

#endif