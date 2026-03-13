#include "attendance_sheet.h"

attendance_sheet::attendance_sheet(QObject *parent)
    : QObject{parent}
{}

attendance_sheet::attendance_sheet(QString id, QString date, QString arrive_time, QString leave_time)
{
    this->_id = id;
    this->_date = date;
    this->_arrive_time = arrive_time;
    this->_leave_time = leave_time;
}

attendance_sheet::attendance_sheet(const attendance_sheet &rhs)
{
    this->_id = rhs._id;
    this->_date = rhs._date;
    this->_arrive_time = rhs._arrive_time;
    this->_leave_time = rhs._leave_time;
}

attendance_sheet &attendance_sheet::operator=(const attendance_sheet &rhs)
{
    if(this == &rhs)
    {
        return *this;
    }
    this->_id = rhs._id;
    this->_date = rhs._date;
    this->_arrive_time = rhs._arrive_time;
    this->_leave_time = rhs._leave_time;
}
