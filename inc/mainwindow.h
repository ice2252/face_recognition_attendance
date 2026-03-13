#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <opencv2/opencv.hpp>
#include "user.h"
#include "mysqlite.h"
#include "attendance_sheet.h"
#include <QDateTime>
#include <QMessageBox>
#include <QFile>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_attendance_clicked();

    void on_pushButton_user_clicked();

    void on_pushButton_attendance_setting_clicked();

    void on_pushButton_system_setting_clicked();

    void on_pushButton_information_entry_clicked();

    void on_pushButton_information_deletion_clicked();

    void on_pushButton_information_update_clicked();

    void on_pushButton_information_inquiry_clicked();

    void on_pushButton_clock_in_clicked();

    void on_pushButton_clock_out_clicked();

    void on_pushButton_att_query_clicked();

    void on_pushButton_att_change_clicked();

    void on_pushButton_att_late_clicked();

    void on_pushButton_att_early_clicked();

    void on_pushButton_att_absenteeism_clicked();

    void on_pushButton_system_setting_arrive_standard_clicked();

    void on_pushButton_system_setting_leave_standard_clicked();

    void on_pushButton_youngster_clicked();

    void on_pushButton_reset_clicked();

private:
    Ui::MainWindow *ui;
    QTimer* timer;
    cv::VideoCapture cap;
    //规定标准下班时间
    QTime after_worktime = QTime(18,0,0);
    //规定标准上班时间
    QTime worktime = QTime(9,0,0);
};
#endif // MAINWINDOW_H
