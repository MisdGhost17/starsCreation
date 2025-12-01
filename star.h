#include "cmath"
#include <QPainter>
#include <QColor>
#include <QTextStream>
#include <random>


extern int numStars;
extern double systemRadius;
extern double distConnect;
extern double dt;

// #ifndef STAR_H
#define STAR_H

int numStars = 30;
double systemRadius = 1e12;
double distConnect = 1e9;
double dt = 10000;

const int dim = 2;
// const int borderMassC = 10;
const double G = 6.67408e-11;
const double massBiggerSun = 3e30,
             massSun = 1.99*pow(10,30),
             massJup = 1.8987*pow(10,27),
             massSaturn = 5.683*pow(10,26),
             massNeptun = 1.024*pow(10,26),
             massUran = 8.681*pow(10,25),
             massEarth = 5.972*pow(10,24),
             massVenus = 4.867*pow(10,24),
             massMars = 6.39*pow(10,23),
             massMercur = 3.285*pow(10,23);
const QColor JupiterColor(200, 150, 100);
const QColor SaturnColor(210, 180, 140);
const QColor UranColor(135, 206, 250);
const QColor NeptunColor(0, 0, 255);
const QColor EarthColor(64, 224, 208);
const QColor VenusColor(255, 255, 224);
const QColor MarsColor(255, 69, 0);
const QColor MercurColor(128, 128, 128);
const double borderMass[] = {massMercur, massMars, massVenus, massEarth,massUran, massNeptun , massSaturn, massJup, massSun, massBiggerSun};
const QColor colStar[] = {MercurColor, MarsColor, VenusColor, EarthColor, UranColor,NeptunColor, SaturnColor, JupiterColor, Qt::yellow, Qt::white};
const int nColor = sizeof(colStar) / sizeof(colStar[0]);

int stepcounter = 0;

double generateRandomMass() {
    std::random_device rd;
    std::mt19937 gen(rd());

    //логарифмическое распределение (чтобы чаще были маленькие объекты, реже большие)
    double logMin = std::log10(massMercur);
    double logMax = std::log10(massJup);
    std::uniform_real_distribution<double> dis(logMin, logMax);

    return std::pow(10.0, dis(gen));
}

class star{
public:
    static int starCounter;
    double x[dim];
    double v[dim];
    double m;
    double f[dim];
    QColor col;
    //конструктор по умолчанию
    star() : m(0) {
        for(int k = 0; k < dim; ++k) {
            x[k] = 0;
            v[k] = 0;
            f[k] = 0;
        }
        col = Qt::white;
        starCounter++;
    }

    star(double *coord, double *speed, double mass);
    ~star(){starCounter--;}

    QColor set_color_for_star(double m){
        for (int i=0; i < nColor;i++){
            if (m <= borderMass[i]){
                col = colStar[i];
                return colStar[i];
            }
        }
        col = Qt::white;
        return Qt::white;
    }

    star& operator=(const star& other){
        if (this == &other) return *this;

        this->m = other.m;
        for (int k = 0; k < dim; k++){
            this->x[k] = other.x[k];
            this->v[k] = other.v[k];
            this->f[k] = other.f[k];
        }
        this->col = other.col;
        return *this;
    }

    star operator + (const star &other) const {
        star result;
        result.m = this->m + other.m;

        for(int k = 0; k < dim; ++k) {
            result.x[k] = (this->x[k] * this->m + other.x[k] * other.m) / result.m;
            result.v[k] = (this->v[k] * this->m + other.v[k] * other.m) / result.m;
            result.f[k] = 0;
        }

        result.set_color_for_star(result.m);
        return result;
    }


};
int star::starCounter = 0;


int ellipse_for_star_mass(double m){
    // mercury 6 + 4 = 10
    // mars = 12
    // venus = 14
    // ...
    for (int i=0; i < 10; i++){
        if (m <= borderMass[i])
            return i;
    }
    return 10;
}


star::star(double *coord, double *speed, double mass){
    for(int k = 0; k < dim; ++k){
        x[k] = coord[k];
        v[k] = speed[k];
    }
    m = mass;
    // col = colStar[nColor-1];  // не годится, если будут объединения объектов, функция намного лучше
    // for(int i = 0; i < nColor-1; ++i){
    //     if(m <= borderMass[i]){
    //         col = colStar[i];
    //         break;
    //     }```
    // }
    col = set_color_for_star(m);
    starCounter++;
}
class galaxy{
public:
    int num;
    star **stars;
    galaxy(int n = numStars):num(n){
        stars = new star*[num];
        double x1[dim] = {0}, v1[dim] = {0};
        stars[0] = new star(x1, v1, 1.98892e30); //самый массивный объект в начале координат (Солнце)
        double rad;
        for(int i = 1; i < num; ++i){
            rad = 0;
            double R = rand() * systemRadius / RAND_MAX,
            fi  = (2 * M_PI * rand()) / RAND_MAX,
            theta = (M_PI * rand()) / RAND_MAX;
            x1[0] = R  * cos(fi);
            x1[1] = R  * sin(fi);
            if(dim == 3){
                x1[0] *= sin(theta);
                x1[1] *= sin(theta);
                x1[3] = R * cos(theta);
            }
            for(int k = 0; k < dim; ++k){
                rad += x1[k] * x1[k];
            }
// вторая космическая скорость
            double absV = sqrt(G * stars[0]->m / sqrt(rad)), alpha = (2 * M_PI * rand()) / RAND_MAX;
//если размерность 3, нужен еще один угол как для координат(два угла годятся и для плоскости, желающие могут сделать)
//            v1[0] = absV * cos(alpha);
//            v1[1] = absV * sin(alpha);
            v1[0] =  absV * sin(fi);
            v1[1] = -absV * cos(fi); // скорость направлена вдоль окружности с центром в начале координат
            stars[i] = new star(x1, v1, generateRandomMass());
        }
    };
    ~galaxy(){delete[] stars;};
    double border[dim];

    void move(){
        double dist;
        double dCoord[dim];
        for(int i = 0; i < num; ++i){

            for(int k = 0; k < dim; ++k){
                if(stars[i]){
                    stars[i]->f[k] = 0;
                }
            }
        }

        for(int i = 0; i < num; i++){
            if(stars[i]){
                for(int j = i + 1; j < num; j++){
                    if(i != j && stars[j]){
                        dist = 0;
                        for(int k = 0; k < dim; ++k){
                            dCoord[k] = stars[i]->x[k] - stars[j]->x[k];
                            dist += dCoord[k] * dCoord[k];
                        }
                        if(sqrt(dist) < distConnect*1.5){
                            /*double tmpM = stars[i]->m + stars[j]->m, tmpX[dim], tmpV[dim];
                            for(int k = 0; k < dim; ++k){
                                tmpX[k] = (stars[i]->x[k] * stars[i]->m + stars[j]->x[k] * stars[j]->m)/tmpM;
                                tmpV[k] = (stars[i]->v[k] * stars[i]->m + stars[j]->v[k] * stars[j]->m)/tmpM;
                            }
                            delete stars[j];
                            stars[j] = nullptr;
                            stars[i]->m = tmpM;
                            for(int k = 0; k < dim; ++k){
                                stars[i]->x[k] = tmpX[k];
                                stars[i]->v[k] = tmpV[k];
                            }
                            stars[i]->set_color_for_star(stars[i]->m);*/

                            star mergedStar = *stars[i] + *stars[j];

                            *stars[i] = mergedStar;

                            delete stars[j];
                            stars[j] = nullptr;
                        }
                    }
                }
            }
        }
        for(int i = 0; i < num; i++){
            if(stars[i]){
                for(int j = i + 1; j < num; j++){
                    if(i != j && stars[j]){
                        dist = 0;
                        for(int k = 0; k < dim; ++k){
                            dCoord[k] = stars[i]->x[k] - stars[j]->x[k];
                            dist += dCoord[k] * dCoord[k];
                        }
                        // dist = sqrt(dist); // для знаменателя пока квадрат, потом возьмем корень
                        for(int k = 0; k < dim; ++k){
                            double tmp = G * stars[i]->m * stars[j]->m / dist;
                            stars[i]->f[k] -= tmp * dCoord[k] / sqrt(dist);
                            stars[j]->f[k] += tmp * dCoord[k] / sqrt(dist);
                        }
                    }
                }
            }
        }
        for(int i = 0; i < num; ++i){
            if(stars[i]){
                for(int k = 0; k < dim; ++k){
                    stars[i]->v[k] += dt * stars[i]->f[k] / stars[i]->m; //можно не делить на массу, а выше суммировать ускорение
                }
                for(int k = 0; k < dim; ++k){
                    stars[i]->x[k] += dt * stars[i]->v[k];
                }
            }
        }
        ++stepcounter;
    }
};


QTextStream& operator << (QTextStream& stream, const star &s) {
    stream << s.m << " "
           << s.x[0] << " " << s.x[1] << " "
           << s.v[0] << " " << s.v[1] << " "
           << s.col.name() << Qt::endl;
    return stream;
}

inline QTextStream& operator<<(QTextStream& stream, const galaxy& g) {
    //сохраняем только активные звезды
    int activeCount = 0;
    for (int i = 0; i < g.num; ++i) {
        if (g.stars[i]) activeCount++;
    }

    stream << activeCount << "\n";

    for (int i = 0; i < g.num; ++i) {
        if (g.stars[i]) {
            stream << *g.stars[i];
        }
    }
    return stream;
}

inline QTextStream& operator>>(QTextStream& stream, galaxy& g) {
    for (int i = 0; i < g.num; ++i) {
        delete g.stars[i];
        g.stars[i] = nullptr;
    }
    delete[] g.stars;

    int activeCount;
    stream >> activeCount;

    //создаем массив для активных звезд
    g.num = activeCount;
    g.stars = new star*[activeCount];
    for (int i = 0; i < activeCount; ++i) {
        g.stars[i] = nullptr;
    }

    for (int i = 0; i < activeCount; ++i) {
        double coord[dim] = {0};
        double speed[dim] = {0};
        double mass = 0;

        stream >> mass;
        for (int j = 0; j < dim; ++j) stream >> coord[j];
        for (int j = 0; j < dim; ++j) stream >> speed[j];

        QString colorName;
        stream >> colorName;

        g.stars[i] = new star(coord, speed, mass);
        g.stars[i]->col = QColor(colorName);
    }

    return stream;
}
