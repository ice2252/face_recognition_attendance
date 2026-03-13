#include "user.h"

user::user(QObject *parent)
    : QObject{parent}
{}

user::user(QString name, QString id, cv::Mat face_feature)
{
    this->_name = name;
    this->_id = id;
    this->_face_feature = face_feature;
}


user::user(const user &rhs)
{
    this->_name = rhs._name;
    this->_id = rhs._id;
    this->_face_feature = rhs._face_feature;
}



user &user::operator=(const user &rhs)
{
    if(this == &rhs)
    {
        return *this;
    }
    this->_name = rhs._name;
    this->_id = rhs._id;
    this->_face_feature = rhs._face_feature;
    return *this;
}

