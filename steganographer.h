#ifndef STEGANOGRAPHER_H
#define STEGANOGRAPHER_H

#include <QVector>

struct BitSettings {
    int rBits;
    int gBits;
    int bBits;
};

class Steganographer {
public:
    Steganographer();

    bool code(QString, QString, BitSettings);
    bool decode(QString, QString, BitSettings);

private:
    QByteArray readFile(QString);
    bool saveFile(QString, QByteArray);

};

#endif // STEGANOGRAPHER_H



