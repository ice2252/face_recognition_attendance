#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "user.h"
#include "attendance_sheet.h"
#include "mysqlite.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    timer = new QTimer(this);
    timer->setInterval(30);
    //connect(timer,SIGNAL(timeout()),this,SLOT())
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_pushButton_attendance_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_attendance);
}


void MainWindow::on_pushButton_user_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_user);
}


void MainWindow::on_pushButton_attendance_setting_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_attendance_setting);
}


void MainWindow::on_pushButton_system_setting_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_system_setting);
}


void MainWindow::on_pushButton_information_entry_clicked()
{
    //读取名字，ID，人脸数据特征值
    QString name = ui->lineEdit_name->text();
    if(name.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入名字");
        return;
    }
    QString id = ui->lineEdit_id->text();
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入id");
        return;
    }
    cv::Mat feature;

    //打开摄像头
    cap.open(0);
    if(!cap.isOpened())
    {
        QMessageBox::warning(this,"警告","打开摄像头错误");
        return;
    }
    //读取人脸
    cv::Mat face;
    cv::Mat face_pos;
    cv::Mat aligned_face;
    cap.read(face);
    if(face.empty())
    {
        return;
    }
    //显示到界面上
    QImage qimg(face.data,face.cols,face.rows,face.step[0],QImage::Format_BGR888);
    ui->label_face->setPixmap(QPixmap::fromImage(qimg));
    ui->label_face->setScaledContents(true);//自适应
    //人脸检测
    std::string fd_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_detection_yunet_2022mar.onnx";
    cv::Ptr<cv::FaceDetectorYN> faceDetector = cv::FaceDetectorYN::create(fd_model,"",cv::Size(face.cols,face.rows));
    faceDetector->detect(face,face_pos);

    if(face_pos.rows <= 0)//若未判断是否读取人脸成功，则在遮挡摄像头的时候，会导致继续执行，当人脸对齐时，alignCrop接口接收空人脸位置触发OpenCV断言错误从而导致错误
    {
        QMessageBox::warning(this,"警告","未检测到人脸，请移除遮挡物");
        return;
    }
    //创建人脸识别对象
    std::string fr_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_recognition_sface_2021dec.onnx";
    cv::Ptr<cv::FaceRecognizerSF> recognizer = cv::FaceRecognizerSF::create(fr_model,"");
    //人脸对齐
    recognizer->alignCrop(face,face_pos,aligned_face);
    //提取特征值
    recognizer->feature(aligned_face,feature);
    //深拷贝
    feature = feature.clone();
    //显示到文本框中
    QString featureStr = "[";
    for (int i = 0; i < feature.cols; ++i)
    {
        uchar val = feature.at<uchar>(0, i);
        featureStr += QString::number(val);
        if (i != feature.cols - 1) featureStr += ", ";
    }
    featureStr += "]";
    ui->textEdit_feature->setText(featureStr);
    //存入数据库
    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //添加用户
    bool ok = mysql->AddUser(name,id,feature);
    if(ok)
    {
        QMessageBox::information(this,"提示","录入新用户信息成功！");
    }
    else
    {
        QMessageBox::information(this,"提示","该id已经注册,录入新用户信息失败");
    }
}

void MainWindow::on_pushButton_information_deletion_clicked()
{
    //获取用户id
    QString id = ui->lineEdit_id->text();
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入id");
        return;
    }
    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //查询id是否存在于数据库
    QList<user> user_list = mysql->QueryUser("");
    int user_flag = 0;
    for(const user& x:user_list)
    {
        if(x._id == id)
        {
            user_flag = 1;
        }
    }
    if(user_flag == 0)
    {
        QMessageBox::warning(this,"警告","用户输入的id为"+id+"的用户表不存在!");
        return;
    }
    //查询id是否存在于考勤表
    QList<attendance_sheet> attendance_sheet_list = mysql->QueryAttendance("");
    int att_sheet_flag = 0;
    for(const attendance_sheet& x:attendance_sheet_list)
    {
        if(x._id == id)
        {
            att_sheet_flag = 1;
        }
    }
    if(att_sheet_flag == 0)
    {
        QMessageBox::warning(this,"警告","用户输入的id为"+id+"的考勤表不存在!");
        return;
    }
    //删除用户表数据
    bool ok_user = mysql->DeleteUser(id);
    if(ok_user)
    {
        QMessageBox::information(this,"提示","id为"+id+"的用户表数据已经删除");
    }
    else
    {
        QMessageBox::information(this,"提示","id为"+id+"的用户表数据删除失败");
    }
    //删除考勤表数据
    bool ok_att_sheet = mysql->DeleteAttendance(id);
    if(ok_att_sheet)
    {
        QMessageBox::information(this,"提示","id为"+id+"的考勤表数据已经删除");
    }
    else
    {
        QMessageBox::information(this,"提示","id为"+id+"的考勤表数据删除失败");
    }
}


void MainWindow::on_pushButton_information_update_clicked()
{
    //获取用户id
    QString id = ui->lineEdit_id->text();
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入id");
        return;
    }
    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //查询id是否存在于数据库
    QList<user> user_list = mysql->QueryUser("");
    int user_flag = 0;
    for(const user& x:user_list)
    {
        if(x._id == id)
        {
            user_flag = 1;
        }
    }
    if(user_flag == 0)
    {
        QMessageBox::warning(this,"警告","用户输入的id为"+id+"的用户表不存在!");
        return;
    }
    //更改用户名
    QString name = ui->lineEdit_name->text();
    if(name.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入名字");
        return;
    }
    //更新特征值
    cv::Mat feature;

    //打开摄像头
    cap.open(0);
    if(!cap.isOpened())
    {
        std::cout<< "open camera error" <<std::endl;
        return;
    }
    //读取人脸
    cv::Mat face;
    cv::Mat face_pos;
    cv::Mat aligned_face;
    cap.read(face);
    if(face.empty())
    {
        return;
    }
    //显示到界面上
    QImage qimg(face.data,face.cols,face.rows,face.step[0],QImage::Format_BGR888);
    ui->label_face->setPixmap(QPixmap::fromImage(qimg));
    ui->label_face->setScaledContents(true);//自适应
    //人脸检测
    std::string fd_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_detection_yunet_2022mar.onnx";
    cv::Ptr<cv::FaceDetectorYN> faceDetector = cv::FaceDetectorYN::create(fd_model,"",cv::Size(face.cols,face.rows));
    faceDetector->detect(face,face_pos);

    if(face_pos.rows <= 0)//若未判断是否读取人脸成功，则在遮挡摄像头的时候，会导致继续执行，当人脸对齐时，alignCrop接口接收空人脸位置触发OpenCV断言错误从而导致错误
    {
        QMessageBox::warning(this,"警告","未检测到人脸，请移除遮挡物");
        return;
    }
    //创建人脸识别对象
    std::string fr_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_recognition_sface_2021dec.onnx";
    cv::Ptr<cv::FaceRecognizerSF> recognizer = cv::FaceRecognizerSF::create(fr_model,"");
    //人脸对齐
    recognizer->alignCrop(face,face_pos,aligned_face);
    //提取特征值
    recognizer->feature(aligned_face,feature);
    //深拷贝
    feature = feature.clone();
    //显示到文本框中
    QString featureStr = "[";
    for (int i = 0; i < feature.cols; ++i)
    {
        uchar val = feature.at<uchar>(0, i);
        featureStr += QString::number(val);
        if (i != feature.cols - 1) featureStr += ", ";
    }
    featureStr += "]";
    ui->textEdit_feature->setText(featureStr);
    //存入数据库
    bool ok_update_user = mysql->UpdateUser(name,id,feature);
    if(ok_update_user)
    {
        QMessageBox::information(this,"提示","id为"+id+"的用户表数据更新成功！");
    }
    else
    {
        QMessageBox::information(this,"提示","id为"+id+"的用户表数据更新失败！");
    }
}


void MainWindow::on_pushButton_information_inquiry_clicked()
{
    //获取用户id
    QString id = ui->lineEdit_id->text();
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入id");
        return;
    }
    //清屏
    ui->lineEdit_name->clear();
    ui->textEdit_feature->clear();
    ui->label_face->clear();
    //查找用户数据并显示
    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //查找id对应的名字和特征值
    QList<user> NowUser = mysql->QueryUser(id);
    //判断id是否在数据库中
    if(NowUser.size() == 0)
    {
        QMessageBox::warning(this,"警告","您输入的用户不存在!");
        return;
    }
    //显示名字
    ui->lineEdit_name->setText(NowUser[0]._name);
    //显示特征值到文本框中
    QString featureStr = "[";
    for (int i = 0; i < NowUser[0]._face_feature.cols; ++i)
    {
        uchar val = NowUser[0]._face_feature.at<uchar>(0, i);
        featureStr += QString::number(val);
        if (i != NowUser[0]._face_feature.cols - 1) featureStr += ", ";
    }
    featureStr += "]";
    ui->textEdit_feature->setText(featureStr);
    QMessageBox::information(this,"提示","id为"+id+"的用户表数据查询成功！");
}

void MainWindow::on_pushButton_clock_in_clicked()
{
    //获取当前用户
    QString id;
    QString date;
    QString arrive_time;
    QString leave_time;

    cv::Mat feature;
    //打开摄像头
    cap.open(0);
    if(!cap.isOpened())
    {
        std::cout<< "open camera error" <<std::endl;
        return;
    }
    //读取人脸
    cv::Mat face;
    cv::Mat face_pos;
    cv::Mat aligned_face;
    cap.read(face);
    if(face.empty())
    {
        return;
    }
    //显示到界面上
    QImage qimg(face.data,face.cols,face.rows,face.step[0],QImage::Format_BGR888);
    ui->label_attendance->setPixmap(QPixmap::fromImage(qimg));
    ui->label_attendance->setScaledContents(true);//自适应
    //人脸检测
    std::string fd_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_detection_yunet_2022mar.onnx";
    cv::Ptr<cv::FaceDetectorYN> faceDetector = cv::FaceDetectorYN::create(fd_model,"",cv::Size(face.cols,face.rows));
    faceDetector->detect(face,face_pos);

    if(face_pos.rows <= 0)//若未判断是否读取人脸成功，则在遮挡摄像头的时候，会导致继续执行，当人脸对齐时，alignCrop接口接收空人脸位置触发OpenCV断言错误从而导致错误
    {
        QMessageBox::warning(this,"警告","未检测到人脸，请移除遮挡物");
        return;
    }
    //创建人脸识别对象
    std::string fr_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_recognition_sface_2021dec.onnx";
    cv::Ptr<cv::FaceRecognizerSF> recognizer = cv::FaceRecognizerSF::create(fr_model,"");
    //人脸对齐
    recognizer->alignCrop(face,face_pos,aligned_face);
    //提取特征值
    recognizer->feature(aligned_face,feature);
    //深拷贝
    feature = feature.clone();

    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //在user表中查询匹配的id
    //获取所有的user信息，保存在list中
    //遍历list中的每一个元素的特征值，特征值距离大于0.5时，确定该用户，同时设置id，若都不匹配，则提示不是公司成员或未录入信息，返回
    QList<user> AllUsers = mysql->QueryUser("");
    for(const user& x:AllUsers)
    {
        double dist = recognizer->match(feature,x._face_feature);
        if(dist>=0.50)
        {
            qDebug() << "早上好，欢迎您，" << x._name;
            // 获取系统的当前时间
            QDateTime current_DateTime = QDateTime::currentDateTime();
            QString now_date = current_DateTime.date().toString("yyyy-MM-dd");
            QString now_time = current_DateTime.time().toString("HH:mm:ss");
            ui->label_usr->setText(QString("早上好，欢迎您，"+x._name));
            ui->label_time->setText(now_date+" "+now_time);
            id = x._id;
            date = now_date;
            arrive_time = now_time;
            leave_time = "0";
        }
    }
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","非本公司成员，或您未录入面部数据！");
        return;
    }
    //存入考勤表数据库
    bool clock_in_ok = mysql->AddAttendance(id,date,arrive_time,leave_time);
    if(clock_in_ok)
    {
        QMessageBox::information(this,"提示","上班打卡成功!");
    }
    else
    {
        QMessageBox::information(this,"提示","您今天已经上班打卡了，无须再次打卡");
    }
}


void MainWindow::on_pushButton_clock_out_clicked()
{
    //获取当前用户
    QString id;
    QString date;
    QString arrive_time;
    QString leave_time;

    cv::Mat feature;
    //打开摄像头
    cap.open(0);
    if(!cap.isOpened())
    {
        std::cout<< "open camera error" <<std::endl;
        return;
    }
    //读取人脸
    cv::Mat face;
    cv::Mat face_pos;
    cv::Mat aligned_face;
    cap.read(face);
    if(face.empty())
    {
        return;
    }
    //显示到界面上
    QImage qimg(face.data,face.cols,face.rows,face.step[0],QImage::Format_BGR888);
    ui->label_attendance->setPixmap(QPixmap::fromImage(qimg));
    ui->label_attendance->setScaledContents(true);//自适应
    //人脸检测
    std::string fd_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_detection_yunet_2022mar.onnx";
    cv::Ptr<cv::FaceDetectorYN> faceDetector = cv::FaceDetectorYN::create(fd_model,"",cv::Size(face.cols,face.rows));
    faceDetector->detect(face,face_pos);

    if(face_pos.rows <= 0)//若未判断是否读取人脸成功，则在遮挡摄像头的时候，会导致继续执行，当人脸对齐时，alignCrop接口接收空人脸位置触发OpenCV断言错误从而导致错误
    {
        QMessageBox::warning(this,"警告","未检测到人脸，请移除遮挡物");
        return;
    }
    //创建人脸识别对象
    std::string fr_model = "D:/opencv/opencv4.5.5-Qt5.14.2-MinGw7.3.0-64/face_recognition_sface_2021dec.onnx";
    cv::Ptr<cv::FaceRecognizerSF> recognizer = cv::FaceRecognizerSF::create(fr_model,"");
    //人脸对齐
    recognizer->alignCrop(face,face_pos,aligned_face);
    //提取特征值
    recognizer->feature(aligned_face,feature);
    //深拷贝
    feature = feature.clone();

    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //在user表中查询匹配的id
    //获取所有的user信息，保存在list中
    //遍历list中的每一个元素的特征值，特征值距离大于0.5时，确定该用户，同时设置id，若都不匹配，则提示不是公司成员或未录入信息，返回
    QList<user> AllUsers = mysql->QueryUser("");
    for(const user& x:AllUsers)
    {
        double dist = recognizer->match(feature,x._face_feature);
        if(dist>=0.50)
        {
            qDebug() << "下午好，欢迎您，" << x._name;
            // 获取系统的当前时间
            QDateTime current_DateTime = QDateTime::currentDateTime();
            QString now_date = current_DateTime.date().toString("yyyy-MM-dd");
            QString now_time = current_DateTime.time().toString("HH:mm:ss");
            ui->label_usr->setText(QString("下午好，欢迎您，"+x._name));
            ui->label_time->setText(now_date+" "+now_time);
            id = x._id;
            QList<attendance_sheet> AllAttendanceSheet = mysql->QueryAttendance(id);
            for(const attendance_sheet& y:AllAttendanceSheet)
            {
                if(id == y._id && now_date == y._date)
                {
                    date = now_date;
                    arrive_time = y._arrive_time;
                    leave_time = now_time;
                    //存入考勤表数据库
                    bool clock_out_update_ok = mysql->UpdateAttendance(id,date,arrive_time,leave_time);
                    if(y._leave_time == QString("0"))
                    {
                        if(clock_out_update_ok)
                        {
                            QMessageBox::information(this,"提示","下班打卡成功!");
                        }
                        else
                        {
                            QMessageBox::information(this,"提示","下班打卡失败!");
                        }
                        return;
                    }
                    else
                    {
                        if(clock_out_update_ok)
                        {
                            QMessageBox::information(this,"提示","下班打卡时间更新成功!");
                        }
                        else
                        {
                            QMessageBox::information(this,"提示","下班打卡时间更新失败!");
                        }
                        return;
                    }
                }
            }
            //未上班打卡，直接下班打卡
            date = now_date;
            arrive_time = "0";
            leave_time = now_time;
        }
    }
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","非本公司成员，或您未录入面部数据！");
        return;
    }
    //存入考勤表数据库
    bool clock_out_ok = mysql->AddAttendance(id,date,arrive_time,leave_time);
    if(clock_out_ok)
    {
        QMessageBox::information(this,"提示","下班打卡成功!");
    }
    else
    {
        QMessageBox::information(this,"提示","下班打卡失败!");
    }
}


void MainWindow::on_pushButton_att_query_clicked()
{
    QString id = ui->lineEdit_attendance_setting_id->text();
    QString date = ui->lineEdit_attendance_setting_date->text();
    //清屏
    ui->tableWidget_attendance_setting->clearContents();//清空所有单元格内容

    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    if(!id.isEmpty())
    {
        if(!date.isEmpty())
        {
            //输入id,同时输入了日期，查询对应id和对应日期的考勤表信息，显示在table中
            QMessageBox::information(this,"提示","您正在查询id为"+id+",日期为"+date+"的考勤表信息,请确保您输入的id存在(可以在用户管理中查询验证),且日期格式正确,如(2025-11-21)");
            //查询
            QDate date_day = QDate::fromString(date,"yyyy-MM-dd");
            if(!date_day.isValid())
            {
                QMessageBox::warning(this,"警告","您输入的日期格式不正确！");
                return;
            }
            QList<attendance_sheet> list = mysql->QueryAttendance(id);
            //设置列数
            ui->tableWidget_attendance_setting->setColumnCount(4);
            //设置表头
            ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"id","日期","上班时间","下班时间"});
            //设置列表的行数
            QList<attendance_sheet> buf_att_sheet;
            for(int i=0;i<list.size();i++)//循环条件不应该为i<list.size() && list.at(i)._date == date，而是i<list.size()，且在内部判断list.at(i)._date == date
            {
                QDate date_this = QDate::fromString(list.at(i)._date,"yyyy-MM-dd");
                if(!date_this.isValid())
                {
                    QMessageBox::warning(this,"警告","日期格式不正确！");
                    return;
                }
                if(date_this == date_day)
                {
                    buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
                }
            }
            ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
            //把数据显示到表格中
            for(int i=0;i<buf_att_sheet.size();i++)
            {
                qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._arrive_time << "," << buf_att_sheet.at(i)._leave_time;
                QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
                QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
                QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._arrive_time);
                QTableWidgetItem *item3 = new QTableWidgetItem(buf_att_sheet.at(i)._leave_time);
                ui->tableWidget_attendance_setting->setItem(i,0,item0);
                ui->tableWidget_attendance_setting->setItem(i,1,item1);
                ui->tableWidget_attendance_setting->setItem(i,2,item2);
                ui->tableWidget_attendance_setting->setItem(i,3,item3);
            }
            QMessageBox::information(this,"提示","数据查询完成!");
        }
        else
        {
            //输入id，但没输入日期，查询所有该id的考勤表，显示在table中
            QMessageBox::information(this,"提示","您正在查询id为"+id+"的考勤表信息,但由于您未输入日期,将查询该id的所有考勤表,请确保您输入的id存在(可以在用户管理中查询验证)");
            //查询
            QList<attendance_sheet> list = mysql->QueryAttendance(id);
            //设置列数
            ui->tableWidget_attendance_setting->setColumnCount(4);
            //设置表头
            ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"id","日期","上班时间","下班时间"});
            //设置列表的行数
            ui->tableWidget_attendance_setting->setRowCount(list.size());
            //把数据显示到表格中
            for(int i=0;i<list.size();i++)
            {
                qDebug() << list.at(i)._id << "," << list.at(i)._date << "," << list.at(i)._arrive_time << "," << list.at(i)._leave_time;
                QTableWidgetItem *item0 = new QTableWidgetItem(list.at(i)._id);
                QTableWidgetItem *item1 = new QTableWidgetItem(list.at(i)._date);
                QTableWidgetItem *item2 = new QTableWidgetItem(list.at(i)._arrive_time);
                QTableWidgetItem *item3 = new QTableWidgetItem(list.at(i)._leave_time);
                ui->tableWidget_attendance_setting->setItem(i,0,item0);
                ui->tableWidget_attendance_setting->setItem(i,1,item1);
                ui->tableWidget_attendance_setting->setItem(i,2,item2);
                ui->tableWidget_attendance_setting->setItem(i,3,item3);
            }
            QMessageBox::information(this,"提示","数据查询完成!");
        }
    }
    else
    {
        if(!date.isEmpty())
        {
            //没有输入id,但输入了日期，查询对应日期的所有考勤表，显示在table中
            QMessageBox::information(this,"提示","您正在查询日期为"+date+"的考勤表信息,由于您未输入id,将为您查询该日期的所有用户的考勤表,请确保您输入的日期格式正确,如(2025-11-21)");
            //查询
            QDate date_day = QDate::fromString(date,"yyyy-MM-dd");
            if(!date_day.isValid())
            {
                QMessageBox::warning(this,"警告","您输入的日期格式不正确！");
                return;
            }
            QList<attendance_sheet> list = mysql->QueryAttendance("");
            //设置列数
            ui->tableWidget_attendance_setting->setColumnCount(4);
            //设置表头
            ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"id","日期","上班时间","下班时间"});
            //设置列表的行数
            QList<attendance_sheet> buf_att_sheet;
            for(int i=0;i<list.size();i++)//循环条件不应该为i<list.size() && list.at(i)._date == date，而是i<list.size()，且在内部判断list.at(i)._date == date
            {
                QDate date_this = QDate::fromString(list.at(i)._date,"yyyy-MM-dd");
                if(!date_this.isValid())
                {
                    QMessageBox::warning(this,"警告","日期格式不正确！");
                    return;
                }
                if(date_this == date_day)
                {
                    buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
                }
            }
            ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
            //把数据显示到表格中
            for(int i=0;i<buf_att_sheet.size();i++)
            {
                qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._arrive_time << "," << buf_att_sheet.at(i)._leave_time;
                QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
                QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
                QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._arrive_time);
                QTableWidgetItem *item3 = new QTableWidgetItem(buf_att_sheet.at(i)._leave_time);
                ui->tableWidget_attendance_setting->setItem(i,0,item0);
                ui->tableWidget_attendance_setting->setItem(i,1,item1);
                ui->tableWidget_attendance_setting->setItem(i,2,item2);
                ui->tableWidget_attendance_setting->setItem(i,3,item3);
            }
            QMessageBox::information(this,"提示","数据查询完成!");
        }
        else
        {
            //没有输入id，同时没有输入日期，查询所有的考勤表，显示在table中
            QMessageBox::information(this,"提示","您正在查询考勤表信息,由于您没有输入id和日期,将为您查询所有id的所有考勤表");
            //查询
            QList<attendance_sheet> list = mysql->QueryAttendance("");
            //设置列数
            ui->tableWidget_attendance_setting->setColumnCount(4);
            //设置表头
            ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"id","日期","上班时间","下班时间"});
            //设置列表的行数
            ui->tableWidget_attendance_setting->setRowCount(list.size());
            //把数据显示到表格中
            for(int i=0;i<list.size();i++)
            {
                qDebug() << list.at(i)._id << "," << list.at(i)._date << "," << list.at(i)._arrive_time << "," << list.at(i)._leave_time;
                QTableWidgetItem *item0 = new QTableWidgetItem(list.at(i)._id);
                QTableWidgetItem *item1 = new QTableWidgetItem(list.at(i)._date);
                QTableWidgetItem *item2 = new QTableWidgetItem(list.at(i)._arrive_time);
                QTableWidgetItem *item3 = new QTableWidgetItem(list.at(i)._leave_time);
                ui->tableWidget_attendance_setting->setItem(i,0,item0);
                ui->tableWidget_attendance_setting->setItem(i,1,item1);
                ui->tableWidget_attendance_setting->setItem(i,2,item2);
                ui->tableWidget_attendance_setting->setItem(i,3,item3);
            }
            QMessageBox::information(this,"提示","数据查询完成!");
        }
    }
}


void MainWindow::on_pushButton_att_change_clicked()
{
    //连接数据库
    mysqlite* mysql = mysqlite::instance();
    //初始化数据库
    mysql->Mysqlite_Init();
    //获取用户输入的id,日期，上班时间，下班时间
    QString id = ui->lineEdit_attendance_setting_id->text();
    if(id.isEmpty())
    {
        QMessageBox::warning(this,"警告","用户未输入id");
        return;
    }
    //如果用户未注册
    QList<user> list_usr = mysql->QueryUser("");
    int flag = 0;//标志位，用来判断是否存在输入id
    for(const user& x:list_usr)
    {
        if(x._id == id)
        {
            flag = 1;
            break;
        }
    }
    if(flag != 1)
    {
        QMessageBox::warning(this,"警告","用户未注册");
        return;
    }
    QString date = ui->lineEdit_attendance_setting_date->text();
    if(date.isEmpty())
    {
        QMessageBox::warning(this,"警告","用户未输入日期");
        return;
    }
    QString arrive_time = ui->lineEdit_attendance_setting_arrive_time->text();
    if(arrive_time.isEmpty())
    {
        QMessageBox::warning(this,"警告","用户未输入上班时间");
        return;
    }
    QString leave_time = ui->lineEdit_attendance_setting_leave_time->text();
    if(leave_time.isEmpty())
    {
        QMessageBox::warning(this,"警告","用户未输入下班时间");
        return;
    }
    //存入数据库，更新（已存在打卡记录）或新增（当日未打卡）
    QList<attendance_sheet> list = mysql->QueryAttendance(id);
    for(const attendance_sheet& x:list)
    {
        if(date == x._date)//已存在打卡记录
        {
            bool update_ok = mysql->UpdateAttendance(id,date,arrive_time,leave_time);
            if(update_ok)
            {
                QMessageBox::information(this,"提示","当日已经存在打卡记录,为您成功更新打卡数据!");
            }
            else
            {
                QMessageBox::information(this,"提示","当日已经存在打卡记录,但更新打卡数据失败!");
            }
            return;
        }
    }
    bool add_ok = mysql->AddAttendance(id,date,arrive_time,leave_time);//新增
    if(add_ok)
    {
        QMessageBox::information(this,"提示","当日无打卡记录,为您成功新增打卡数据!");
    }
    else
    {
        QMessageBox::information(this,"提示","当日无打卡记录,但新增打卡数据失败!");
    }
}


void MainWindow::on_pushButton_att_late_clicked()
{
    //获取日期
    QString date = ui->lineEdit_attendance_setting_date->text();
    if(!date.isEmpty())
    {
        QMessageBox::information(this,"提示","您正在查询日期为"+date+"的迟到信息,请确保您输入的日期格式正确,如(2025-11-21)");
        QDate date_in_day = QDate::fromString(date,"yyyy-MM-dd");
        if(!date_in_day.isValid())
        {
            QMessageBox::warning(this,"警告","日期格式错误");
            return;
        }
        //获取所有员工的某天的考勤表，输入日期
        mysqlite* mysql = mysqlite::instance();
        mysql->Mysqlite_Init();
        QList<attendance_sheet> list = mysql->QueryAttendance("");
        //设置列数
        ui->tableWidget_attendance_setting->setColumnCount(3);
        //设置表头
        ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"迟到id","日期","上班时间"});
        //设置列表的行数
        QList<attendance_sheet> buf_att_sheet;
        for(int i=0;i<list.size();i++)//循环条件不应该为i<list.size() && list.at(i)._date == date，而是i<list.size()，且在内部判断list.at(i)._date == date
        {
            QDate date_day = QDate::fromString(list.at(i)._date,"yyyy-MM-dd");
            if(!date_day.isValid())
            {
                QMessageBox::warning(this,"警告","日期格式错误");
                return;
            }
            if(date_in_day == date_day)
            {
                QTime check = QTime::fromString(list.at(i)._arrive_time,"HH:mm:ss");
                if(!check.isValid())
                {
                    QMessageBox::warning(this,"警告","打卡时间格式错误");
                    return;
                }
                if(check > worktime)
                {
                    buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
                }
            }
        }
        ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
        //把数据显示到表格中
        for(int i = 0;i<buf_att_sheet.size();i++)
        {
            qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._arrive_time;
            QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
            QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
            QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._arrive_time);
            ui->tableWidget_attendance_setting->setItem(i,0,item0);
            ui->tableWidget_attendance_setting->setItem(i,1,item1);
            ui->tableWidget_attendance_setting->setItem(i,2,item2);
        }
        QMessageBox::information(this,"提示","数据查询完成!");
    }
    //获取所有员工全部的考勤表
    else
    {
        QMessageBox::information(this,"提示","您正在查询迟到信息,由于您未输入日期,将为您查询所有日期的迟到信息");
        //获取所有员工全部的考勤表
        mysqlite* mysql = mysqlite::instance();
        mysql->Mysqlite_Init();
        QList<attendance_sheet> list = mysql->QueryAttendance("");
        //设置列数
        ui->tableWidget_attendance_setting->setColumnCount(3);
        //设置表头
        ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"迟到id","日期","上班时间"});
        //设置列表的行数
        QList<attendance_sheet> buf_att_sheet;
        for(int i=0;i<list.size();i++)
        {
            QTime check = QTime::fromString(list.at(i)._arrive_time,"HH:mm:ss");
            if(!check.isValid())
            {
                QMessageBox::warning(this,"警告","打卡时间格式错误");
                return;
            }
            if(check > worktime)
            {
                buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
            }
        }
        ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
        //把数据显示到表格中
        for(int i = 0;i<buf_att_sheet.size();i++)
        {
            qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._arrive_time;
            QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
            QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
            QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._arrive_time);
            ui->tableWidget_attendance_setting->setItem(i,0,item0);
            ui->tableWidget_attendance_setting->setItem(i,1,item1);
            ui->tableWidget_attendance_setting->setItem(i,2,item2);
        }
        QMessageBox::information(this,"提示","数据查询完成!");
    }
}


void MainWindow::on_pushButton_att_early_clicked()
{
    //获取日期
    QString date = ui->lineEdit_attendance_setting_date->text();
    if(!date.isEmpty())
    {
        //获取所有员工的某天的考勤表，输入日期
        QMessageBox::information(this,"提示","您正在查询日期为"+date+"的早退信息,请确保您输入的日期格式正确,如(2025-11-21)");
        QDate date_in_day = QDate::fromString(date,"yyyy-MM-dd");
        if(!date_in_day.isValid())
        {
            QMessageBox::warning(this,"警告","日期格式错误");
            return;
        }
        mysqlite* mysql = mysqlite::instance();
        mysql->Mysqlite_Init();
        QList<attendance_sheet> list = mysql->QueryAttendance("");
        //设置列数
        ui->tableWidget_attendance_setting->setColumnCount(3);
        //设置表头
        ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"早退id","日期","下班时间"});
        //设置列表的行数
        QList<attendance_sheet> buf_att_sheet;
        for(int i=0;i<list.size();i++)//循环条件不应该为i<list.size() && list.at(i)._date == date，而是i<list.size()，且在内部判断list.at(i)._date == date
        {
            QDate date_day = QDate::fromString(list.at(i)._date,"yyyy-MM-dd");
            if(!date_day.isValid())
            {
                QMessageBox::warning(this,"警告","日期格式错误");
                return;
            }
            if(date_in_day == date_day)
            {
                QTime check = QTime::fromString(list.at(i)._leave_time,"HH:mm:ss");
                if(!check.isValid())
                {
                    QMessageBox::warning(this,"警告","打卡时间格式错误");
                    return;
                }
                if(check < after_worktime)
                {
                    buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
                }
            }
        }
        ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
        //把数据显示到表格中
        for(int i = 0;i<buf_att_sheet.size();i++)
        {
            qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._leave_time;
            QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
            QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
            QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._leave_time);
            ui->tableWidget_attendance_setting->setItem(i,0,item0);
            ui->tableWidget_attendance_setting->setItem(i,1,item1);
            ui->tableWidget_attendance_setting->setItem(i,2,item2);
        }
        QMessageBox::information(this,"提示","数据查询完成!");
    }
    //获取所有员工全部的考勤表
    else
    {
        //获取所有员工全部的考勤表
        QMessageBox::information(this,"提示","您正在查询早退信息,由于您没有输入日期,将为您查询所有日期的早退信息");
        mysqlite* mysql = mysqlite::instance();
        mysql->Mysqlite_Init();
        QList<attendance_sheet> list = mysql->QueryAttendance("");
        //设置列数
        ui->tableWidget_attendance_setting->setColumnCount(3);
        //设置表头
        ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"早退id","日期","下班时间"});
        //设置列表的行数
        QList<attendance_sheet> buf_att_sheet;
        for(int i=0;i<list.size();i++)
        {
            QTime check = QTime::fromString(list.at(i)._leave_time,"HH:mm:ss");
            if(!check.isValid())
            {
                QMessageBox::warning(this,"警告","打卡时间格式错误");
                return;
            }
            if(check < after_worktime)
            {
                buf_att_sheet.append(attendance_sheet(list.at(i)._id,list.at(i)._date,list.at(i)._arrive_time,list.at(i)._leave_time));
            }
        }
        ui->tableWidget_attendance_setting->setRowCount(buf_att_sheet.size());
        //把数据显示到表格中
        for(int i = 0;i<buf_att_sheet.size();i++)
        {
            qDebug() << buf_att_sheet.at(i)._id << "," << buf_att_sheet.at(i)._date << "," << buf_att_sheet.at(i)._leave_time;
            QTableWidgetItem *item0 = new QTableWidgetItem(buf_att_sheet.at(i)._id);
            QTableWidgetItem *item1 = new QTableWidgetItem(buf_att_sheet.at(i)._date);
            QTableWidgetItem *item2 = new QTableWidgetItem(buf_att_sheet.at(i)._leave_time);
            ui->tableWidget_attendance_setting->setItem(i,0,item0);
            ui->tableWidget_attendance_setting->setItem(i,1,item1);
            ui->tableWidget_attendance_setting->setItem(i,2,item2);
        }
        QMessageBox::information(this,"提示","数据查询完成!");
    }
}


void MainWindow::on_pushButton_att_absenteeism_clicked()
{
    QString day_str = ui->lineEdit_attendance_setting_date->text();
    if(day_str.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入查找日期!");
        return;
    }
    QDate day = QDate::fromString(day_str,"yyyy-MM-dd");
    if(!day.isValid())
    {
        QMessageBox::warning(this,"警告","请输入正确的日期格式!,如（2025-11-21)");
        return;
    }
    //获取所有员工全部的考勤表
    mysqlite* mysql = mysqlite::instance();
    mysql->Mysqlite_Init();
    QList<attendance_sheet> list = mysql->QueryAttendance("");
    QList<user> list_usr = mysql->QueryUser("");
    //设置列数
    ui->tableWidget_attendance_setting->setColumnCount(2);
    //设置表头
    ui->tableWidget_attendance_setting->setHorizontalHeaderLabels({"旷工id","旷工用户名"});
    //设置列表的行数
    QList<QString> user_acctive_list;
    for(int i = 0;i<list.size();i++)
    {
        QDate day_this = QDate::fromString(list.at(i)._date,"yyyy-MM-dd");
        if(!day_this.isValid())
        {
            QMessageBox::warning(this,"警告","日期格式不对");
            return;
        }
        if(day_this == day)
        {
            user_acctive_list.append(list.at(i)._id);
        }
    }
    qDebug() << user_acctive_list;
    int size = list_usr.size() - user_acctive_list.size();
    ui->tableWidget_attendance_setting->setRowCount(size);
    QList<user> buf_acctive_user;
    for(int i = 0;i<list_usr.size();i++)
    {
        int flag = 0;
        for(int j = 0;j<user_acctive_list.size();j++)
        {
            if(user_acctive_list.at(j) == list_usr.at(i)._id)
            {
                flag = 1;
            }
        }
        if(flag == 0)
        {
            buf_acctive_user.append(user(list_usr.at(i)._name,list_usr.at(i)._id,list_usr.at(i)._face_feature));
        }
    }
    for(int i = 0;i<buf_acctive_user.size();i++)
    {
        qDebug() << buf_acctive_user.at(i)._id << "," << buf_acctive_user.at(i)._name ;
        QTableWidgetItem *item0 = new QTableWidgetItem(buf_acctive_user.at(i)._id);
        QTableWidgetItem *item1 = new QTableWidgetItem(buf_acctive_user.at(i)._name);
        ui->tableWidget_attendance_setting->setItem(i,0,item0);
        ui->tableWidget_attendance_setting->setItem(i,1,item1);
    }
    QMessageBox::information(this,"提示","数据查询完成!");
}


void MainWindow::on_pushButton_system_setting_arrive_standard_clicked()
{
    //读取文本框的时间
    QString Time = ui->lineEdit_system_setting_time->text();
    if(Time.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入时间!");
        return;
    }
    QTime new_worktime = QTime::fromString(Time,"HH:mm:ss");
    if(!new_worktime.isValid())
    {
        QMessageBox::warning(this,"警告","时间格式不正确,请输入正确的时间格式,如(09:00:00)");
        return;
    }
    //写入标准上班时间
    worktime = new_worktime;
    QMessageBox::information(this,"提示","修改上班基准时间成功!");
}


void MainWindow::on_pushButton_system_setting_leave_standard_clicked()
{
    //读取文本框的时间
    QString Time = ui->lineEdit_system_setting_time->text();
    if(Time.isEmpty())
    {
        QMessageBox::warning(this,"警告","请输入时间!");
        return;
    }
    QTime new_after_worktime = QTime::fromString(Time,"HH:mm:ss");
    if(!new_after_worktime.isValid())
    {
        QMessageBox::warning(this,"警告","时间格式不正确,请输入正确的时间格式,如(17:00:00)");
        return;
    }
    //写入标准上班时间
    after_worktime = new_after_worktime;
    QMessageBox::information(this,"提示","修改下班基准时间成功!");
}


void MainWindow::on_pushButton_youngster_clicked()
{
    //打开样式表
    QFile file("../../../qss.txt");
    bool ok = file.open(QFile::ReadOnly|QFile::Text);
    if(!ok)
    {
        QMessageBox::warning(this,"警告","样式表打开失败");
        return;
    }
    //将样式表应用到界面
    this->setStyleSheet(file.readAll());


    //删除文本
    ui->pushButton_clock_in->setText("");
    ui->pushButton_clock_out->setText("");
    ui->pushButton_youngster->setText("");
    ui->pushButton_reset->setText("");

    QMessageBox::information(this,"EngageKiss","恭喜你，成功切换主题!");

    file.close();
}

void MainWindow::on_pushButton_reset_clicked()
{
    //恢复被删掉的文本
    ui->pushButton_clock_in->setText("上班打卡");
    ui->pushButton_clock_out->setText("下班打卡");
    ui->pushButton_youngster->setText("青春版");
    ui->pushButton_reset->setText("重置");
    this->setStyleSheet("");

    QMessageBox::information(this,"提示","切换为默认主题成功!");
}


