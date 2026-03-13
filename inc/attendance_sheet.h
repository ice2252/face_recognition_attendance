#ifndef ATTENDANCE_SHEET_H
#define ATTENDANCE_SHEET_H

#include <QObject>

class attendance_sheet : public QObject
{
    Q_OBJECT
public:
    explicit attendance_sheet(QObject *parent = nullptr);
    attendance_sheet(QString id,QString date,QString arrive_time,QString leave_time);
    attendance_sheet(const attendance_sheet& rhs);
    attendance_sheet& operator=(const attendance_sheet& rhs);
    QString _id;
    QString _date;
    QString _arrive_time;
    QString _leave_time;

signals:
};

#endif // ATTENDANCE_SHEET_H
