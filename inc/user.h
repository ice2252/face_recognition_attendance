#ifndef USER_H
#define USER_H

#include <QObject>
#include <opencv2/opencv.hpp>

class user : public QObject
{
    Q_OBJECT
public:
    explicit user(QObject *parent = nullptr);
    user(QString name,QString id,cv::Mat face_feature);
    user(const user& rhs);
    user& operator=(const user& rhs);
    QString _name;
    QString _id;
    cv::Mat _face_feature;
signals:
};

#endif // USER_H
