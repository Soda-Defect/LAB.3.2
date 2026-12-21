#ifndef CSV_H
#define CSV_H

#include "catalog/Catalog.h"
#include <QByteArray>
#include <QString>

void loadCatalog(Catalog &catalog, const QString &fileName);
void saveCatalog(const Catalog &catalog, const QString &fileName);
void saveBytes(const QString &fileName, const QByteArray &bytes);

#endif 