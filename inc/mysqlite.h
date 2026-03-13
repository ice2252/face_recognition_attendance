#ifndef MYSQLITE_H
#define MYSQLITE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "user.h"
#include "attendance_sheet.h"
#include <opencv2/opencv.hpp>

class mysqlite : public QObject
{
    Q_OBJECT
public:
    static mysqlite* instance();
    //创建数据库关系表
    static void Mysqlite_Init();

    bool AddUser(QString name,QString id,cv::Mat feature);
    bool AddAttendance(QString id,QString date,QString arrive_time,QString leave_time);

    bool DeleteUser(QString id);
    bool DeleteAttendance(QString id);

    bool UpdateUser(QString name,QString id,cv::Mat feature);
    bool UpdateAttendance(QString id,QString date,QString arrive_time,QString leave_time);

    QList<user> QueryUser(QString id);
    QList<attendance_sheet> QueryAttendance(QString id);


    static QByteArray MyMattoQbyteArray(const cv::Mat &feature);//将存储的Qbytearrry转换成cv::Mat
    static cv::Mat MyQbyteArraytoMat(const QByteArray &bytearray);//将cv::Mat转换成Qbytearrry存储


private:
    explicit mysqlite(QObject *parent = nullptr);
    mysqlite(const mysqlite& rhs) = delete;
    mysqlite& operator=(const mysqlite& rhs) = delete;

    QSqlDatabase db;//数据库连接对象
    QList<user> UserList;
    QList<attendance_sheet> AttendanceList;
signals:
};

#endif // MYSQLITE_H
