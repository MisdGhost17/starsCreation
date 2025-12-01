#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QFile>
#include <QTextStream>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    bool ellipse = false;
    const QString textB[2] = {"Start", "Stop"};
    QTimer *timer = new QTimer(this);

private:
    bool isRunning = true;
    Ui::MainWindow *ui;

    QString hoverInfo;              //текст для отображения при наведении
    QPoint hoverPos;                //позиция курсора
    int hoveredStarIndex = -1;

    //для отслеживания загруженной системы из файла
    bool isSystemLoadedFromFile = false;
    QString loadedFileName;

    int findStarUnderCursor(const QPoint &mousePos);

    QString getStarInfo(int starIndex);

    void updateMassiveStarsInfo();
    void updateSystemPhysics();
    void saveSystemState();
    void loadSystemState();
    void updateMassDistribution();

    //статистика слияний
    int mergeCount = 0;
    int initialStarCount = 0;
    QVector<int> massDistribution;

    //параметры системы
    int numStars = 30;
    double systemRadius = 1e12;
    double distConnect = 1e9;
    double timeStep = 10000;

    void applySettings();
    void updateStatistics();
    void reloadSystemWithNewSettings();

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event);

private slots:

    void buttonText();
    void onSaveButtonClicked();
    void onLoadButtonClicked();
    void onApplySettingsClicked();
    void onResetStatisticsClicked();
    void onStartClicked();
    void onStopClicked();
};

#endif // MAINWINDOW_H
