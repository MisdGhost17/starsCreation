#include "mainwindow.h"
#include "math.h"
#include "ui_mainwindow.h"
#include <QPainter>
#include <QTime>
#include <star.h>
#include <algorithm>
#include <vector>
#include <QFileDialog>
#include <QMessageBox>


galaxy *galactika = new galaxy;

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), ui(new Ui::MainWindow){
    ui->setupUi(this);

    setMouseTracking(true);
    ui->centralwidget->setMouseTracking(true);

    //устанавливаем начальные значения в поля ввода
    ui->spinStarCount->setValue(numStars);
    ui->spinSystemRadius->setValue(systemRadius);
    ui->spinMergeDistance->setValue(distConnect);
    ui->spinTimeStep->setValue(timeStep);

    isRunning = true;
    ui->pushButtonStop->setEnabled(true);
    ui->pushButtonStart->setEnabled(false);

    //валидаторы
    ui->spinSystemRadius->setRange(1e9, 1e15);
    ui->spinMergeDistance->setRange(1e6, 1e12);
    ui->spinTimeStep->setRange(1, 1e6);
    ui->spinStarCount->setRange(1, 1000);


    //конектим функции к кнопкам
    connect(timer, &QTimer::timeout, this, QOverload<>::of(&MainWindow::update));
    connect(ui->pushButtonSave, &QPushButton::clicked, this, &MainWindow::onSaveButtonClicked);
    connect(ui->pushButtonLoad, &QPushButton::clicked, this, &MainWindow::onLoadButtonClicked);

    connect(ui->pushButtonApplySettings, &QPushButton::clicked, this, &MainWindow::onApplySettingsClicked);
    connect(ui->pushButtonResetStats, &QPushButton::clicked, this, &MainWindow::onResetStatisticsClicked);

    connect(ui->pushButtonStart, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(ui->pushButtonStop, &QPushButton::clicked, this, &MainWindow::onStopClicked);

    massDistribution.resize(10);
    massDistribution.fill(0);
    initialStarCount = numStars;
    updateStatistics();

    timer->start(1);
}


MainWindow::~MainWindow(){
    if (galactika) {
        delete galactika;
        galactika = nullptr;
    };
    delete ui;
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    QPoint mousePos = event->pos();
    hoverPos = mousePos;

    //ищем звезду под курсором
    int starIndex = findStarUnderCursor(mousePos);

    if (starIndex != hoveredStarIndex) {
        hoveredStarIndex = starIndex;
        if (starIndex != -1) {
            hoverInfo = getStarInfo(starIndex);
        } else {
            hoverInfo.clear();
        }
        update(); //перерисовываем окно
    }

    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::leaveEvent(QEvent *event)
{
    hoveredStarIndex = -1;
    hoverInfo.clear();
    update();
    QMainWindow::leaveEvent(event);
}

int MainWindow::findStarUnderCursor(const QPoint &mousePos) {
    if (!galactika) return -1;

    int screenWidth = this->width();
    int screenHeight = this->height();
    int centerX = screenWidth / 2;
    int centerY = screenHeight / 2;
    double coefX = qMin(screenWidth, screenHeight) / 2 / 1.2e12;

    for (int i = 0; i < galactika->num; ++i) {
        if (galactika->stars[i]) {
            star* s = galactika->stars[i];

            int screenX = s->x[0] * coefX + centerX;
            int screenY = s->x[1] * coefX + centerY;
            int starSize = 10 + ellipse_for_star_mass(s->m);

            int hoverSize = starSize;
            QRect starRect(screenX - hoverSize/3, screenY - hoverSize/3,
                           hoverSize, hoverSize);

            if (starRect.contains(mousePos)) {
                return i;
            }
        }
    }
    return -1;
}

QString MainWindow::getStarInfo(int starIndex)
{
    if (!galactika || starIndex < 0 || starIndex >= galactika->num || !galactika->stars[starIndex]) {
        return QString();
    }

    star* s = galactika->stars[starIndex];

    //определяем название планеты по массе
    QString planetName = "Неизвестный объект";

    if (s->m <= borderMass[0]) {
        planetName = "Меркурий";
    } else if (s->m <= borderMass[1]) {
        planetName = "Марс";
    } else if (s->m <= borderMass[2]) {
        planetName = "Венера";
    } else if (s->m <= borderMass[3]) {
        planetName = "Земля";
    } else if (s->m <= borderMass[4]) {
        planetName = "Нептун";
    } else if (s->m <= borderMass[5]) {
        planetName = "Уран";
    } else if (s->m <= borderMass[6]) {
        planetName = "Сатурн";
    } else if (s->m <= borderMass[7]) {
        planetName = "Юпитер";
    } else if (s->m <= borderMass[8]) {
        planetName = "Солнце";
    } else {
        planetName = "Сверхмассивный объект";
    }

    QString info = QString(
                       "Обьект #%1\n"
                       "Планета: %2\n"
                       "Масса: %3 кг\n"
                       "Позиция: X=%4 м\n"
                       "           Y=%5 м\n"
                       "Скорость: Vx=%6 м/с\n"
                       "           Vy=%7 м/с"
                       ).arg(starIndex)
                       .arg(planetName)
                       .arg(s->m, 0, 'e', 2)
                       .arg(s->x[0], 0, 'e', 2)
                       .arg(s->x[1], 0, 'e', 2)
                       .arg(s->v[0], 0, 'e', 2)
                       .arg(s->v[1], 0, 'e', 2);

    return info;
}

void MainWindow::onStartClicked()
{
    if (!isRunning) {
        //запуск системы
        timer->start(1);
        isRunning = true;

        //меняем состояние кнопок
        ui->pushButtonStart->setEnabled(false);
        ui->pushButtonStop->setEnabled(true);
    }
}

void MainWindow::onStopClicked()
{
    if (isRunning) {
        //остановка системы
        timer->stop();
        isRunning = false;

        //меняем состояние кнопок
        ui->pushButtonStart->setEnabled(true);
        ui->pushButtonStop->setEnabled(false);
    }
}

void MainWindow::updateSystemPhysics() {
    if (!galactika) return;

    double totalMass = 0.0;
    double momentumX = 0.0, momentumY = 0.0;
    double angularMomentum = 0.0;
    double kineticEnergy = 0.0;
    double potentialEnergy = 0.0;

    //расчет суммарных величин
    for (int i = 0; i < galactika->num; ++i) {
        if (galactika->stars[i]) {
            star* s = galactika->stars[i];

            //общая масса
            totalMass += s->m;

            //импульс
            momentumX += s->m * s->v[0];
            momentumY += s->m * s->v[1];

            //кинетическая энергия
            kineticEnergy += 0.5 * s->m * (s->v[0]*s->v[0] + s->v[1]*s->v[1]);

            //момент импульса
            angularMomentum += s->m * (s->x[0]*s->v[1] - s->x[1]*s->v[0]);

            for (int j = 0; j < nColor; ++j) {
                if (s->m <= borderMass[j]) {
                    if (j < massDistribution.size()) {
                        massDistribution[j]++;
                    }
                    break;
                }
            }
        }
    }

    //расчет потенциальной энергии
    for (int i = 0; i < galactika->num; ++i) {
        if (galactika->stars[i]) {
            for (int j = i + 1; j < galactika->num; ++j) {
                if (galactika->stars[j]) {
                    double dx = galactika->stars[i]->x[0] - galactika->stars[j]->x[0];
                    double dy = galactika->stars[i]->x[1] - galactika->stars[j]->x[1];
                    double distance = sqrt(dx*dx + dy*dy);

                    if (distance > 1e-10) { //збегаем деления на ноль
                        potentialEnergy -= G * galactika->stars[i]->m * galactika->stars[j]->m / distance;
                    }
                }
            }
        }
    }


    double totalEnergy = kineticEnergy + potentialEnergy;
    double totalMomentum = sqrt(momentumX*momentumX + momentumY*momentumY);

    ui->labelTotalMass->setText(QString("%1 кг").arg(totalMass, 0, 'e', 3));
    ui->labelMomentum->setText(QString("%1 кг*m/с").arg(totalMomentum, 0, 'e', 3));
    ui->labelAngularMomentum->setText(QString("%1 кг·m²/с").arg(angularMomentum, 0, 'e', 3));
    ui->labelKineticEnergy->setText(QString("%1 Дж").arg(kineticEnergy, 0, 'e', 3));
    ui->labelPotentialEnergy->setText(QString("%1 Дж").arg(potentialEnergy, 0, 'e', 3));
    ui->labelTotalEnergy->setText(QString("%1 Дж").arg(totalEnergy, 0, 'e', 3));

    updateStatistics();
}

//функция сохранения состояния системы
void MainWindow::saveSystemState() {
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить состояние системы", "", "Galaxy Files (*.dat);;All Files (*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
        return;
    }

    QTextStream out(&file);
    out.setRealNumberPrecision(15);

    //сохраняем количество активных звезд
    int activeCount = 0;
    for (int i = 0; i < galactika->num; ++i) {
        if (galactika->stars[i]) activeCount++;
    }
    out << activeCount << "\n";

    //сохраняем данные каждой звезды
    for (int i = 0; i < galactika->num; ++i) {
        if (galactika->stars[i]) {
            star* s = galactika->stars[i];
            out << s->m << " "
                << s->x[0] << " " << s->x[1] << " "
                << s->v[0] << " " << s->v[1] << " "
                << s->col.name() << "\n";
        }
    }

    file.close();
    QMessageBox::information(this, "Успех", QString("Состояние системы сохранено\nЗвезд: %1").arg(activeCount));
}

//функция загрузки состояния системы
void MainWindow::loadSystemState() {
    QString fileName = QFileDialog::getOpenFileName(this, "Загрузить состояние системы", "", "Galaxy Files (*.dat);;All Files (*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения");
        return;
    }

    QTextStream in(&file);

    int starCount;
    in >> starCount;

    galaxy* tempGalaxy = new galaxy(starCount);

    //удаляем старые звезды во временной галактике
    for (int i = 0; i < tempGalaxy->num; ++i) {
        delete tempGalaxy->stars[i];
        tempGalaxy->stars[i] = nullptr;
    }

    //загружаем данные в временную галактику
    for (int i = 0; i < starCount; ++i) {
        double mass, x0, x1, v0, v1;
        QString colorName;

        in >> mass >> x0 >> x1 >> v0 >> v1 >> colorName;

        double coord[2] = {x0, x1};
        double speed[2] = {v0, v1};

        tempGalaxy->stars[i] = new star(coord, speed, mass);
        tempGalaxy->stars[i]->col = QColor(colorName);
    }

    file.close();


    if (galactika) {
        delete galactika;
    }

    galactika = tempGalaxy;

    numStars = starCount;

    isSystemLoadedFromFile = true;
    loadedFileName = fileName;

    ui->spinStarCount->setValue(numStars);

    stepcounter = 0;
    mergeCount = 0;
    initialStarCount = starCount;
    massDistribution.fill(0);

    updateStatistics();

    QMessageBox::information(this, "Успех", QString("Состояние системы загружено\nЗвезд: %1").arg(starCount));
    update();
}


void MainWindow::reloadSystemWithNewSettings() {
    if (isSystemLoadedFromFile) {
        //перезагружаем систему из того же файла
        QFile file(loadedFileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);

            int starCount;
            in >> starCount;

            galaxy* tempGalaxy = new galaxy(starCount);

            for (int i = 0; i < tempGalaxy->num; ++i) {
                delete tempGalaxy->stars[i];
                tempGalaxy->stars[i] = nullptr;
            }

            for (int i = 0; i < starCount; ++i) {
                double mass, x0, x1, v0, v1;
                QString colorName;

                in >> mass >> x0 >> x1 >> v0 >> v1 >> colorName;

                double coord[2] = {x0, x1};
                double speed[2] = {v0, v1};

                tempGalaxy->stars[i] = new star(coord, speed, mass);
                tempGalaxy->stars[i]->col = QColor(colorName);
            }

            file.close();

            if (galactika) {
                delete galactika;
            }
            galactika = tempGalaxy;

            //обновляем параметры
            distConnect = ui->spinMergeDistance->value();
            timeStep = ui->spinTimeStep->value();
            dt = timeStep;

            numStars = starCount;
            ui->spinStarCount->setValue(numStars);

            updateStatistics();
        }
    } else {
        //если система не загружена из файла делаем новую
        applySettings();
    }
}

//слоты для кнопок
void MainWindow::onSaveButtonClicked() {
    saveSystemState();
}

void MainWindow::onLoadButtonClicked() {
    loadSystemState();
}

//информация о массивных звездах
void MainWindow::updateMassiveStarsInfo() {
    if (!galactika) return;
    //создаем вектор пар: масса и индекс звезды
    std::vector<std::pair<double, int>> starMasses;

    for(int i = 0; i < galactika->num; ++i) {
        if(galactika->stars[i]) {
            starMasses.push_back({galactika->stars[i]->m, i});
        }
    }

    //сортируем по массе в порядке убывания
    std::sort(starMasses.rbegin(), starMasses.rend());

    //топ 3 самых массивных
    int count = std::min(3, static_cast<int>(starMasses.size()));

    for(int i = 0; i < count; ++i) {
        int starIndex = starMasses[i].second;
        star* s = galactika->stars[starIndex];

        QString info = QString("Масса: %1 \nПозиция: (%2, %3)\n"
                               "Скорость: (%4, %5)")
                           .arg(s->m, 0, 'e', 2)
                           .arg(s->x[0], 0, 'e', 2)
                           .arg(s->x[1], 0, 'e', 2)
                           .arg(s->v[0], 0, 'e', 2)
                           .arg(s->v[1], 0, 'e', 2);

        if(i == 0) ui->label_star1->setText(info);
        else if(i == 1) ui->label_star2->setText(info);
        else if(i == 2) ui->label_star3->setText(info);
    }

    //если звезд меньше 3, очищаем оставшиеся labels
    if(count < 3) ui->label_star3->setText("Нет данных");
    if(count < 2) ui->label_step->setText("Нет данных");

    double totalMass = 0;
    for(int i = 0; i < galactika->num; ++i) {
        if(galactika->stars[i]) {
            totalMass += galactika->stars[i]->m;
        }
    }
    ui->label_total_mass->setText(QString("Общая масса системы: %1").arg(totalMass, 0, 'e', 2));
}

void MainWindow::buttonText(){
    if(ui->pushButtonStart->text()==textB[0]){
        ui->pushButtonStart->setText(textB[1]);
        connect(timer, &QTimer::timeout, this, QOverload<>::of(&MainWindow::update));
    }else{
        ui->pushButtonStart->setText(textB[0]);
        disconnect(timer, &QTimer::timeout, this, QOverload<>::of(&MainWindow::update));
    }
    return;
}


void MainWindow::paintEvent(QPaintEvent *e) {
    Q_UNUSED(e);

    if (!galactika) return;

    QPainter painter(this);
    QPen pen(Qt::black, 1, Qt::SolidLine);
    painter.setPen(pen);

    QTime time = QTime::currentTime();

    QBrush brush;
    brush.setStyle(Qt::SolidPattern);

    int screenWidth = this->width();
    int screenHeight = this->height();

    int centerX = screenWidth / 2;
    int centerY = screenHeight / 2;

    double coefX = qMin(screenWidth, screenHeight) / 2 / 1.2e12;

    for(int i = 0; i < galactika->num; ++i){
        if(galactika->stars[i]){
            brush.setColor(galactika->stars[i]->col);
            if(!i) brush.setColor(Qt::yellow);
            painter.setBrush(brush);

            int screenX = galactika->stars[i]->x[0] * coefX + centerX;
            int screenY = galactika->stars[i]->x[1] * coefX + centerY;
            int starSize = 6 + ellipse_for_star_mass(galactika->stars[i]->m);

            if(screenX >= 0 && screenX < screenWidth &&
                screenY >= 0 && screenY < screenHeight) {
                painter.drawEllipse(screenX - starSize/2, screenY - starSize/2,
                                    starSize, starSize);
            }
        }
    }
    if (hoveredStarIndex != -1 && !hoverInfo.isEmpty()) {
        //настройки стиля всплывающего окна
        QFont font = painter.font();
        font.setPointSize(10);
        painter.setFont(font);

        //прямоугольник для текста
        QFontMetrics metrics(font);
        QRect textRect = metrics.boundingRect(QRect(0, 0, 250, 150), Qt::TextWordWrap, hoverInfo);
        textRect.moveTo(hoverPos.x() + 15, hoverPos.y() + 15);

        //фон окна
        painter.setBrush(QColor(105, 105, 105));
        painter.drawRect(textRect.adjusted(-5, -5, 5, 5));

        //рисуем текст
        painter.setPen(Qt::white);
        painter.drawText(textRect, Qt::TextWordWrap, hoverInfo);
    }

    if (isRunning) {
        int starsBeforeMove = star::starCounter;
        galactika->move();
        int starsAfterMove = star::starCounter;

        int mergesThisStep = starsBeforeMove - starsAfterMove;
        if(mergesThisStep > 0) {
            mergeCount += mergesThisStep;
        }
    }

    updateMassiveStarsInfo();
    updateSystemPhysics();

    // ui->lineEdit->setText(QString::number(star::starCounter));
    // ui->lineEdit_2->setText(QString::number(galactika->stars[0]->m));
    // ui->lineEdit_3->setText(QString::number(galactika->stars[0]->x[0]));
    ui->label_time->setText(time.toString());
    ui->label_step->setText(QString::number(stepcounter));
}

void MainWindow::onApplySettingsClicked()
{
    applySettings();
}

void MainWindow::onResetStatisticsClicked()
{
    int tempStarCount = 0;
    if (galactika) {
        for (int i = 0; i < galactika->num; ++i) {
            if (galactika->stars[i]) tempStarCount++;
        }
    }
    initialStarCount = tempStarCount;
    mergeCount = 0;
    massDistribution.fill(0);
    updateStatistics();
}

void MainWindow::applySettings()
{
    //получаем новые значения из полей ввода
    double newMergeDistance = ui->spinMergeDistance->value();
    double newTimeStep = ui->spinTimeStep->value();

    if (isSystemLoadedFromFile) {
        reloadSystemWithNewSettings();
    } else {
        int newStarCount = ui->spinStarCount->value();
        double newSystemRadius = ui->spinSystemRadius->value();

        //обновляем глобальные переменные
        numStars = newStarCount;
        systemRadius = newSystemRadius;
        distConnect = newMergeDistance;
        timeStep = newTimeStep;
        dt = newTimeStep;

        //удаляем старую галактику и создаем новую
        if (galactika) {
            delete galactika;
            galactika = nullptr;
        }

        galactika = new galaxy(numStars);

        //сбрасываем статистику
        mergeCount = 0;
        initialStarCount = numStars;
        massDistribution.fill(0);
        stepcounter = 0;

        //сбрасываем флаг загруженной системы
        isSystemLoadedFromFile = false;
        loadedFileName.clear();
    }

    updateStatistics();
    QMessageBox::information(this, "Настройки", "Параметры системы обновлены!");
}

void MainWindow::updateMassDistribution()
{
    //сбрасываем распределение
    massDistribution.fill(0);

    //пересчитываем заново
    for(int i = 0; i < galactika->num; ++i) {
        if(galactika->stars[i]) {
            star* s = galactika->stars[i];
            bool categorized = false;

            //ищем подходящую категорию
            for(int j = 0; j < nColor; ++j) {
                if(s->m <= borderMass[j]) {
                    if(j < massDistribution.size()) {
                        massDistribution[j]++;
                    }
                    categorized = true;
                    break;
                }
            }

            //если масса больше всех границ - попадает в последнюю категорию
            if(!categorized && !massDistribution.isEmpty()) {
                massDistribution[massDistribution.size()-1]++;
            }
        }
    }
}


void MainWindow::updateStatistics()
{
    updateMassDistribution();

    int currentStarsCount = 0;
    if (galactika) {
        for (int i = 0; i < galactika->num; ++i) {
            if (galactika->stars[i]) currentStarsCount++;
        }
    }

    //обновляем статистику в интерфейсе
    ui->labelInitialStars->setText(QString::number(initialStarCount));
    ui->labelCurrentStars->setText(QString::number(currentStarsCount));
    ui->labelTotalMerges->setText(QString::number(mergeCount));

    if (initialStarCount > 0) {
        ui->labelMergeRate->setText(QString::number(mergeCount * 100.0 / initialStarCount, 'f', 1) + "%");
    }

    QString distributionText;
    QStringList massCategories = {
        "Меркурий",
        "Марс",
        "Венера",
        "Земля",
        "Нептун",
        "Уран",
        "Сатурн",
        "Юпитер",
        "Солнце",
        "Сверхмассивные"
    };

    for (int i = 0; i < massDistribution.size(); ++i) {
        if (massDistribution[i] > 0) {
            distributionText += QString("%1: %2 объектов\n")
                                    .arg(massCategories[i])
                                    .arg(massDistribution[i]);
        }
    }

    if(distributionText.isEmpty()) {
        distributionText = "Нет активных объектов";
    }

    ui->textMassDistribution->setPlainText(distributionText);
}
