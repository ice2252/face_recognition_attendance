#include "mysqlite.h"

#include <QIODevice>

mysqlite::mysqlite(QObject *parent)
    : QObject{parent}
{
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("../../../demo.db");
    bool ok = db.open();
    if(!ok)
    {
        qDebug() << "open db error" << db.lastError().text();
        exit(1);
    }
    qDebug() << "db init success!";
}

mysqlite *mysqlite::instance()
{
    static mysqlite my;
    return &my;
}

void mysqlite::Mysqlite_Init()
{
    QString sql_usr = "create table if not exists user(name text not null,id text primary key,face_feature text not null);";
    QString sql_attendance = "create table if not exists attendance(id text not null,date text not null,arrive_time text not null,leave_time text not null,primary key (id,date));";
    QSqlQuery query;
    bool ok = query.exec(sql_usr);
    if(!ok)
    {
        qDebug() << "create table user error: " << query.lastError().text();
        return;
    }
    qDebug() << "create table user success!";
    ok = query.exec(sql_attendance);
    if(!ok)
    {
        qDebug() << "create table attendance error: " << query.lastError().text();
        return;
    }
    qDebug() << "create table attendance success!";
}

bool mysqlite::AddUser(QString name, QString id, cv::Mat feature)
{
    QSqlQuery query;
    query.prepare("insert into user(name,id,face_feature) values (:name,:id,:face_feature);");
    query.bindValue(":name",name);
    query.bindValue(":id",id);
    query.bindValue(":face_feature",MyMattoQbyteArray(feature));
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "add user error: " << query.lastError().text();
        return false;
    }
    qDebug() << "add user success!" ;
    return true;
}

bool mysqlite::AddAttendance(QString id, QString date, QString arrive_time, QString leave_time)
{
    QSqlQuery query;
    query.prepare("insert into attendance(id,date,arrive_time,leave_time) values (:id,:date,:arrive_time,:leave_time);");
    query.bindValue(":id",id);
    query.bindValue(":date",date);
    query.bindValue(":arrive_time",arrive_time);
    query.bindValue(":leave_time",leave_time);
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "add attendance error: " << query.lastError().text();
        return false;
    }
    qDebug() << "add attendance success!" ;
    return true;
}

bool mysqlite::DeleteUser(QString id)
{
    QSqlQuery query;
    query.prepare("delete from user where id=:id;");
    query.bindValue(":id",id);
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "delete user error: " << query.lastError().text();
        return false;
    }
    qDebug() << "delete user success!";
    return true;
}

bool mysqlite::DeleteAttendance(QString id)
{
    QSqlQuery query;
    query.prepare("delete from attendance where id=:id;");
    query.bindValue(":id",id);
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "delete attendance error: " << query.lastError().text();
        return false;
    }
    qDebug() << "delete attendance success!";
    return true;
}

bool mysqlite::UpdateUser(QString name, QString id, cv::Mat feature)
{
    QSqlQuery query;
    query.prepare("update user set name=:name,face_feature=:face_feature where id=:id;");
    query.bindValue(":name",name);
    query.bindValue(":id",id);
    query.bindValue(":face_feature",MyMattoQbyteArray(feature));
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "update user error: " << query.lastError().text();
        return false;
    }
    qDebug() << "update user success!";
    return true;
}

bool mysqlite::UpdateAttendance(QString id, QString date, QString arrive_time, QString leave_time)
{
    QSqlQuery query;
    query.prepare("update attendance set arrive_time=:arrive_time,leave_time=:leave_time where id=:id AND date = :date;");
    query.bindValue(":id",id);
    query.bindValue(":date",date);
    query.bindValue(":arrive_time",arrive_time);
    query.bindValue(":leave_time",leave_time);
    bool ok = query.exec();
    if(!ok)
    {
        qDebug() << "update attendance error: " << query.lastError().text();
        return false;
    }
    qDebug() << "update attendance success!";
    return true;
}

QList<user> mysqlite::QueryUser(QString id)
{
    QList<user> list;

    QSqlQuery query;
    if(!id.isEmpty())//输入用户id
    {
        query.prepare("select name,id,face_feature from user where id=:id;");
        query.bindValue(":id",id);
        bool ok = query.exec();
        if(!ok)
        {
            qDebug() << "QueryUser error: " << query.lastError().text();
            return list;
        }
    }
    else//不输入查询所有用户
    {
        query.prepare("select name,id,face_feature from user;");
        bool ok = query.exec();
        if(!ok)
        {
            qDebug() << "QueryUser error: " << query.lastError().text();
            return list;
        }
    }
    while(query.next())
    {
        QString name = query.value(0).toString();
        QString id = query.value(1).toString();
        cv::Mat feature = MyQbyteArraytoMat(query.value(2).toByteArray());
        list.append(user(name,id,feature));
    }
    qDebug() << "Queryuser success";
    return list;
}

QList<attendance_sheet> mysqlite::QueryAttendance(QString id)
{
    QList<attendance_sheet> list;
    QSqlQuery query;
    if(!id.isEmpty())
    {
        query.prepare("select id,date,arrive_time,leave_time from attendance where id=:id;");
        query.bindValue(":id",id);
        bool ok = query.exec();
        if(!ok)
        {
            qDebug() << "QueryAttendance error: " << query.lastError().text();
            return list;
        }
    }
    else
    {
        query.prepare("select id,date,arrive_time,leave_time from attendance;");
        bool ok = query.exec();
        if(!ok)
        {
            qDebug() << "QueryAttendance error: " << query.lastError().text();
            return list;
        }
    }
    while(query.next())
    {
        QString id = query.value(0).toString();
        QString date = query.value(1).toString();
        QString arrive_time = query.value(2).toString();
        QString leave_time = query.value(3).toString();
        list.append(attendance_sheet(id,date,arrive_time,leave_time));
    }
    qDebug() << "QueryAttendance success!";
    return list;
}

QByteArray mysqlite::MyMattoQbyteArray(const cv::Mat &feature)
{
    QByteArray bytearray;
    QDataStream stream(&bytearray,QIODevice::WriteOnly);
    stream << feature.rows << feature.cols << feature.type();//存储矩阵尺寸和类型
    size_t datasize = feature.rows * feature.cols * feature.elemSize();
    stream.writeRawData(reinterpret_cast<const char*>(feature.data),datasize);//存储像素数据
    return bytearray;
}

cv::Mat mysqlite::MyQbyteArraytoMat(const QByteArray &bytearray)
{
    QDataStream stream(bytearray);
    int rows,cols,type;
    stream >> rows >> cols >> type;
    cv::Mat feature(rows,cols,type);
    stream.readRawData(reinterpret_cast<char*>(feature.data),feature.rows * feature.cols * feature.elemSize());
    return feature;
}



