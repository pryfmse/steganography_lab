#include "steganographer.h"

#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <QImage>

Steganographer::Steganographer() {}

bool Steganographer::code(QString secret_file, QString container_file, BitSettings settings) {
    QByteArray secretData = readFile(secret_file);
    if (secretData.isEmpty()) {
        return false;
    }

    QByteArray Hide;

    int dataSize = secretData.size();
    Hide.append(reinterpret_cast<char*>(&dataSize), 4);

    QFileInfo fileInfo(secret_file);
    QString fileName = fileInfo.fileName();
    QByteArray fileNameBytes = fileName.toUtf8();
    int nameLength = fileNameBytes.size();
    Hide.append(reinterpret_cast<char*>(&nameLength), 4);

    Hide.append(fileNameBytes);
    Hide.append(secretData);

    QVector<bool> bits;
    for (char byte : Hide) {
        for (int i = 0; i < 8; i++) {
            bits.append((byte >> i) & 1);
        }
    }

    QImage container(container_file);
    if (container.isNull()) {
        return false;
    }
    container = container.convertToFormat(QImage::Format_RGB32);

    uchar* pixels = container.bits();
    int bitIndex = 0;
    int pixelCount = container.width() * container.height();

    for (int i = 0; i < pixelCount * 4 && bitIndex < bits.size(); i += 4) {
        uchar& blue = pixels[i];
        uchar& green = pixels[i + 1];
        uchar& red = pixels[i + 2];

        for (int bitPos = 0; bitPos < settings.bBits && bitIndex < bits.size(); bitPos++) {
            uchar clearMask = ~(1 << bitPos);
            blue = blue & clearMask;

            blue = blue | (bits[bitIndex++] << bitPos);
        }

        for (int bitPos = 0; bitPos < settings.gBits && bitIndex < bits.size(); bitPos++) {
            uchar clearMask = ~(1 << bitPos);
            green = green & clearMask;
            green = green | (bits[bitIndex++] << bitPos);
        }

        for (int bitPos = 0; bitPos < settings.rBits && bitIndex < bits.size(); bitPos++) {
            uchar clearMask = ~(1 << bitPos);
            red = red & clearMask;
            red = red | (bits[bitIndex++] << bitPos);
        }
    }

    return container.save(container_file, "BMP");
}

bool Steganographer::decode(QString container_file, QString secret_file, BitSettings settings) {
    QImage stegoImage(container_file);
    if (stegoImage.isNull()) {
        return false;
    }
    stegoImage = stegoImage.convertToFormat(QImage::Format_RGB32);

    QVector<bool> bits;
    uchar* pixels = stegoImage.bits();
    int pixelCount = stegoImage.width() * stegoImage.height();

    for (int i = 0; i < pixelCount * 4; i += 4) {
        uchar blue = pixels[i];
        uchar green = pixels[i + 1];
        uchar red = pixels[i + 2];

        bits.append(blue & 1);
        bits.append(green & 1);
        bits.append(red & 1);
    }

    int dataSize = 0;
    for (int i = 0; i < 32; i++) {
        if (bits[i]) dataSize |= (1 << (i % 8));
    }

    int nameLength = 0;
    for (int i = 32; i < 64; i++) {
        if (bits[i]) nameLength |= (1 << ((i - 32) % 8));
    }

    QByteArray fileName;
    for (int byteIdx = 0; byteIdx < nameLength; byteIdx++) {
        char byte = 0;
        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int index = 64 + byteIdx * 8 + bitIdx;  // ← 64!
            if (index < bits.size() && bits[index]) {
                byte |= (1 << bitIdx);
            }
        }
        fileName.append(byte);
    }

    QByteArray result;
    int dataStartIndex = 64 + nameLength * 8;
    for (int byteIdx = 0; byteIdx < dataSize; byteIdx++) {
        char byte = 0;
        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int index = dataStartIndex + byteIdx * 8 + bitIdx;
            if (index < bits.size() && bits[index]) {
                byte |= (1 << bitIdx);
            }
        }
        result.append(byte);
    }

    QFileInfo outputInfo(secret_file);
    QString outputPath = outputInfo.path() + "/" + QString::fromUtf8(fileName);
    return saveFile(outputPath, result);
}

QByteArray Steganographer::readFile(QString path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

bool Steganographer::saveFile(QString path, QByteArray data) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(data) == data.size();
}
