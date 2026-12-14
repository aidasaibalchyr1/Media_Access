#ifndef REPORTFILE_H
#define REPORTFILE_H

#include "account.h"
#include <QDate>
#include <QString>

namespace media {

QString saveReport(Database& database, const Account& account, const QDate& start, const QDate& end);

}

#endif
