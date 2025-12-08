#include "steganographer.h"
#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <QImage>
#include <QDebug>

Steganographer::Steganographer() {}

bool Steganographer::code(QString secret_file, QString container_file, BitSettings settings) {
    qDebug() << "=== ENCODE START ===";
    qDebug() << "Secret file:" << secret_file;
    qDebug() << "Container:" << container_file;
    qDebug() << "Settings: R=" << settings.rBits << "G=" << settings.gBits << "B=" << settings.bBits;

    // 1. Читаем секретный файл
    QByteArray secretData = readFile(secret_file);
    if (secretData.isEmpty()) {
        qDebug() << "ERROR: Cannot read secret file";
        return false;
    }
    qDebug() << "Secret data size:" << secretData.size() << "bytes";

    // 2. Подготавливаем имя файла
    QFileInfo fileInfo(secret_file);
    QString fileName = fileInfo.fileName();
    QByteArray fileNameBytes = fileName.toUtf8();

    qDebug() << "Filename:" << fileName << "(" << fileNameBytes.size() << "bytes)";

    // 3. Формируем данные для скрытия
    QByteArray dataToHide;

    // 3.1. Размер данных (4 байта)
    quint32 dataSize = secretData.size();
    dataToHide.append(reinterpret_cast<const char*>(&dataSize), 4);

    // 3.2. Длина имени (4 байта)
    quint32 nameLength = fileNameBytes.size();
    dataToHide.append(reinterpret_cast<const char*>(&nameLength), 4);

    // 3.3. Само имя
    dataToHide.append(fileNameBytes);

    // 3.4. Данные файла
    dataToHide.append(secretData);

    qDebug() << "Total data to hide:" << dataToHide.size() << "bytes";
    qDebug() << "Header: size=" << dataSize << "nameLen=" << nameLength;

    // 4. Покажем заголовок
    qDebug() << "=== HEADER BYTES ===";
    for (int i = 0; i < 8; i++) {
        quint8 byte = static_cast<quint8>(dataToHide[i]);
        qDebug() << QString("Byte %1: %2 = %3")
                        .arg(i)
                        .arg(QString::number(byte, 2).rightJustified(8, '0'))
                        .arg(byte);
    }

    // 5. Конвертируем в биты
    QVector<bool> bits;
    for (char byte : dataToHide) {
        for (int i = 0; i < 8; i++) {
            bits.append((byte >> i) & 1);  // младший бит первым
        }
    }
    qDebug() << "Total bits to embed:" << bits.size();

    // 6. Загружаем контейнер
    QImage container(container_file);
    if (container.isNull()) {
        qDebug() << "ERROR: Cannot load container";
        return false;
    }
    container = container.convertToFormat(QImage::Format_RGB32);

    int width = container.width();
    int height = container.height();
    int pixelCount = width * height;
    int bitsPerPixel = settings.rBits + settings.gBits + settings.bBits;
    int totalCapacity = pixelCount * bitsPerPixel;

    qDebug() << "Container:" << width << "x" << height << "pixels";
    qDebug() << "Bits per pixel:" << bitsPerPixel;
    qDebug() << "Total capacity:" << totalCapacity << "bits";

    if (bits.size() > totalCapacity) {
        qDebug() << "ERROR: Container too small!";
        qDebug() << "Need:" << bits.size() << "bits, have:" << totalCapacity << "bits";
        return false;
    }

    // 7. Внедряем данные
    uchar* pixels = container.bits();
    int bitIndex = 0;
    int embeddedBits = 0;

    for (int i = 0; i < pixelCount * 4 && bitIndex < bits.size(); i += 4) {
        uchar& blue = pixels[i];
        uchar& green = pixels[i + 1];
        uchar& red = pixels[i + 2];

        // Blue канал
        for (int bitPos = 0; bitPos < settings.bBits && bitIndex < bits.size(); bitPos++) {
            uchar mask = ~(1 << bitPos);  // маска для очистки бита
            bool bitValue = bits[bitIndex++];

            // Очищаем бит и устанавливаем новое значение
            blue = (blue & mask) | (bitValue << bitPos);
            embeddedBits++;
        }

        // Green канал
        for (int bitPos = 0; bitPos < settings.gBits && bitIndex < bits.size(); bitPos++) {
            uchar mask = ~(1 << bitPos);
            bool bitValue = bits[bitIndex++];

            green = (green & mask) | (bitValue << bitPos);
            embeddedBits++;
        }

        // Red канал
        for (int bitPos = 0; bitPos < settings.rBits && bitIndex < bits.size(); bitPos++) {
            uchar mask = ~(1 << bitPos);
            bool bitValue = bits[bitIndex++];

            red = (red & mask) | (bitValue << bitPos);
            embeddedBits++;
        }
    }

    qDebug() << "Embedded" << embeddedBits << "bits";
    qDebug() << "Remaining bits:" << (bits.size() - embeddedBits);

    // 8. Сохраняем результат
    bool saved = container.save(container_file, "BMP");
    qDebug() << "Saved:" << saved;
    qDebug() << "=== ENCODE END ===";

    return saved;
}

bool Steganographer::decode(QString container_file, QString output_dir, BitSettings settings) {
    qDebug() << "=== DECODE START ===";
    qDebug() << "Container:" << container_file;
    qDebug() << "Output dir:" << output_dir;
    qDebug() << "Settings: R=" << settings.rBits << "G=" << settings.gBits << "B=" << settings.bBits;

    // 1. Загружаем стего-изображение
    QImage stegoImage(container_file);
    if (stegoImage.isNull()) {
        qDebug() << "ERROR: Cannot load stego image";
        return false;
    }
    stegoImage = stegoImage.convertToFormat(QImage::Format_RGB32);

    int width = stegoImage.width();
    int height = stegoImage.height();
    int pixelCount = width * height;

    qDebug() << "Image:" << width << "x" << height << "pixels";
    qDebug() << "Total pixels:" << pixelCount;

    // 2. Извлекаем биты В ТОМ ЖЕ ПОРЯДКЕ, ЧТО И ПРИ ЗАПИСИ
    QVector<bool> bits;
    uchar* pixels = stegoImage.bits();

    // Покажи первые 4 пикселя для отладки
    qDebug() << "=== FIRST 4 PIXELS ===";
    for (int pixelIdx = 0; pixelIdx < 4; pixelIdx++) {
        int i = pixelIdx * 4;
        uchar blue = pixels[i];
        uchar green = pixels[i + 1];
        uchar red = pixels[i + 2];

        qDebug() << QString("Pixel %1: B=%2 (%3) G=%4 (%5) R=%6 (%7)")
                        .arg(pixelIdx)
                        .arg((int)blue).arg(QString::number(blue, 2).rightJustified(8, '0'))
                        .arg((int)green).arg(QString::number(green, 2).rightJustified(8, '0'))
                        .arg((int)red).arg(QString::number(red, 2).rightJustified(8, '0'));
    }

    for (int i = 0; i < pixelCount * 4; i += 4) {
        uchar blue = pixels[i];
        uchar green = pixels[i + 1];
        uchar red = pixels[i + 2];

        // Blue канал - биты 0, 1, 2... (mладшие биты первыми)
        for (int bitPos = 0; bitPos < settings.bBits; bitPos++) {
            bool bit = (blue >> bitPos) & 1;
            bits.append(bit);
        }

        // Green канал
        for (int bitPos = 0; bitPos < settings.gBits; bitPos++) {
            bool bit = (green >> bitPos) & 1;
            bits.append(bit);
        }

        // Red канал
        for (int bitPos = 0; bitPos < settings.rBits; bitPos++) {
            bool bit = (red >> bitPos) & 1;
            bits.append(bit);
        }
    }

    qDebug() << "Extracted" << bits.size() << "bits";

    // 3. Проверяем достаточно ли битов для заголовка
    if (bits.size() < 64) {
        qDebug() << "ERROR: Not enough bits for header";
        return false;
    }

    // 4. Восстанавливаем заголовок - ПОДРОБНАЯ ОТЛАДКА
    qDebug() << "=== HEADER DEBUG ===";

    // 4.1. Размер данных (первые 32 бита = 4 байта)
    qDebug() << "DATA SIZE (first 32 bits):";
    quint32 dataSize = 0;
    for (int byteIdx = 0; byteIdx < 4; byteIdx++) {
        quint8 byteValue = 0;
        QString bitStr;

        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int index = byteIdx * 8 + bitIdx;
            bool bit = bits[index];
            bitStr += bit ? "1" : "0";

            if (bit) {
                byteValue |= (1 << bitIdx);
            }
        }

        qDebug() << QString("  Byte %1: %2 = %3 (0x%4)")
                        .arg(byteIdx)
                        .arg(bitStr)
                        .arg(byteValue)
                        .arg(QString::number(byteValue, 16));

        dataSize |= (byteValue << (byteIdx * 8));
    }
    qDebug() << "dataSize reconstructed:" << dataSize << "(0x" << QString::number(dataSize, 16) << ")";

    // 4.2. Длина имени (биты 32-63 = 4 байта)
    qDebug() << "NAME LENGTH (next 32 bits):";
    quint32 nameLength = 0;
    for (int byteIdx = 0; byteIdx < 4; byteIdx++) {
        quint8 byteValue = 0;
        QString bitStr;

        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int index = 32 + byteIdx * 8 + bitIdx;
            bool bit = bits[index];
            bitStr += bit ? "1" : "0";

            if (bit) {
                byteValue |= (1 << bitIdx);
            }
        }

        qDebug() << QString("  Byte %1: %2 = %3 (0x%4)")
                        .arg(byteIdx)
                        .arg(bitStr)
                        .arg(byteValue)
                        .arg(QString::number(byteValue, 16));

        nameLength |= (byteValue << (byteIdx * 8));
    }
    qDebug() << "nameLength reconstructed:" << nameLength << "(0x" << QString::number(nameLength, 16) << ")";

    // 5. Проверяем корректность заголовка
    if (nameLength > 1000 || nameLength == 0) {
        qDebug() << "ERROR: Invalid nameLength:" << nameLength;
        return false;
    }

    if (dataSize == 0) {
        qDebug() << "ERROR: dataSize is 0";
        return false;
    }

    // 6. Извлекаем имя файла
    QByteArray fileName;
    int nameStartBit = 64;
    int nameEndBit = nameStartBit + nameLength * 8;

    qDebug() << "Filename starts at bit:" << nameStartBit;
    qDebug() << "Filename ends at bit:" << nameEndBit;

    if (bits.size() < nameEndBit) {
        qDebug() << "ERROR: Not enough bits for filename";
        qDebug() << "Need:" << nameEndBit << "bits, have:" << bits.size() << "bits";
        return false;
    }

    qDebug() << "Extracting filename (" << nameLength << "bytes):";
    for (int byteIdx = 0; byteIdx < nameLength; byteIdx++) {
        char byte = 0;
        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int bitIndex = nameStartBit + byteIdx * 8 + bitIdx;
            if (bits[bitIndex]) {
                byte |= (1 << bitIdx);
            }
        }
        fileName.append(byte);

        // Покажем первые 10 символов
        if (byteIdx < 10) {
            qDebug() << QString("  Byte %1: %2 = '%3' (0x%4)")
            .arg(byteIdx)
                .arg((int)byte)
                .arg(QChar(byte).isPrint() ? QChar(byte) : '.')
                .arg(QString::number((quint8)byte, 16));
        }
    }

    qDebug() << "Filename:" << QString::fromUtf8(fileName);

    // 7. Извлекаем данные
    int dataStartBit = nameEndBit;
    int dataEndBit = dataStartBit + dataSize * 8;

    qDebug() << "Data starts at bit:" << dataStartBit;
    qDebug() << "Data ends at bit:" << dataEndBit;
    qDebug() << "Total bits available:" << bits.size();

    if (bits.size() < dataEndBit) {
        qDebug() << "ERROR: Not enough bits for data";
        qDebug() << "Need:" << dataEndBit << "bits, have:" << bits.size() << "bits";
        return false;
    }

    QByteArray fileData;
    qDebug() << "Extracting" << dataSize << "bytes of data...";

    for (int byteIdx = 0; byteIdx < dataSize; byteIdx++) {
        char byte = 0;
        for (int bitIdx = 0; bitIdx < 8; bitIdx++) {
            int bitIndex = dataStartBit + byteIdx * 8 + bitIdx;
            if (bits[bitIndex]) {
                byte |= (1 << bitIdx);
            }
        }
        fileData.append(byte);
    }

    qDebug() << "Extracted" << fileData.size() << "bytes of data";

    // 8. Проверим первые 16 байт данных
    qDebug() << "First 16 bytes of extracted data:";
    for (int i = 0; i < qMin(16, fileData.size()); i++) {
        quint8 byte = static_cast<quint8>(fileData[i]);
        qDebug() << QString("  [%1] %2 = 0x%3")
                        .arg(i, 2)
                        .arg(QString::number(byte, 2).rightJustified(8, '0'))
                        .arg(QString::number(byte, 16));
    }

    // 9. Сохраняем файл
    QString outputPath = output_dir + "/" + QString::fromUtf8(fileName);
    qDebug() << "Saving to:" << outputPath;

    bool saved = saveFile(outputPath, fileData);
    qDebug() << "Saved:" << saved;
    qDebug() << "=== DECODE END ===";

    return saved;
}

QByteArray Steganographer::readFile(QString path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "ERROR: Cannot open file for reading:" << path;
        return QByteArray();
    }
    QByteArray data = file.readAll();
    file.close();
    return data;
}

bool Steganographer::saveFile(QString path, QByteArray data) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "ERROR: Cannot open file for writing:" << path;
        return false;
    }
    qint64 bytesWritten = file.write(data);
    file.close();

    bool success = (bytesWritten == data.size());
    if (!success) {
        qDebug() << "ERROR: Written" << bytesWritten << "of" << data.size() << "bytes";
    }
    return success;
}
