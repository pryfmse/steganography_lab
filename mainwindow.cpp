#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "steganographer.h"

#include <QPushButton>
#include <QFileDialog>
#include <QPixmap>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->btn_input, &QPushButton::clicked, this, &MainWindow::findInput);
    connect(ui->btn_output, &QPushButton::clicked, this, &MainWindow::findOutput);
    connect(ui->code_btn, &QPushButton::clicked, this, &MainWindow::code);
    connect(ui->decode_btn, &QPushButton::clicked, this, &MainWindow::decode);

    ui->logs->setText("Выберите входные данные");
    ui->progressBar->setValue(0);

    ui->spinBox_B->setRange(0, 7);
    ui->spinBox_G->setRange(0, 7);
    ui->spinBox_R->setRange(0, 7);

}

void MainWindow::findInput() {
    QString input_file = QFileDialog::getOpenFileName(this, "Выберите файл");

    if (!input_file.isEmpty()) {
        ui->logs->setText("Входной файл выбран");
        ui->input->setText(input_file);
    } else {
        ui->logs->setText("Ошибка! Выберите входной файл");
    }
}

void MainWindow::findOutput() {
    QString input_file = QFileDialog::getOpenFileName(this, "Выберите файл");

    if (!input_file.isEmpty()) {
        ui->logs->setText("Файл результата выбран");
        ui->output->setText(input_file);
    } else {
        ui->logs->setText("Ошибка! Выберите файл результата");
    }
}

void MainWindow::code() {
    ui->logs->setText("Начинаем кодирование...");
    ui->progressBar->setValue(10);

    BitSettings settings;
    settings.rBits = ui->spinBox_R->value();
    settings.gBits = ui->spinBox_G->value();
    settings.bBits = ui->spinBox_B->value();

    ui->logs->setText("Настройки битов загружены");
    ui->progressBar->setValue(20);

    Steganographer steg;

    ui->progressBar->setValue(30);

    bool exit_code = steg.code(ui->input->toPlainText(), ui->output->toPlainText(), settings);

    ui->progressBar->setValue(100);

    if (!exit_code) {
        ui->logs->setText("Кодирование завершилось с ошибкой. Проверьте настройки");
    } else {
        ui->logs->setText("Кодирование успешно завершено");
        QPixmap pixmap(ui->output->toPlainText());
        ui->res->setPixmap(pixmap.scaled(ui->res->size(),
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

}

void MainWindow::decode() {
    ui->logs->setText("Начинаем декодирование...");
    ui->progressBar->setValue(10);

    QString stegoImagePath = ui->input->toPlainText().trimmed();

    if (stegoImagePath.isEmpty()) {
        ui->logs->setText("Ошибка: не выбран стего-изображение!");
        return;
    }

    QString filePath = ui->output->toPlainText().trimmed();
    QFileInfo fileInfo(filePath);
    QString outputDir;

    if (!filePath.isEmpty() && fileInfo.exists()) {
        // Если указан путь к файлу - берем папку этого файла
        outputDir = fileInfo.path();
        qDebug() << "Using existing file path directory:" << outputDir;
    } else if (!filePath.isEmpty()) {
        // Если указан путь, но файла нет - пытаемся использовать как папку
        QDir dir(filePath);
        if (dir.exists()) {
            outputDir = filePath;
            qDebug() << "Using path as directory:" << outputDir;
        } else {
            // Создаем папку
            outputDir = QFileDialog::getExistingDirectory(this,
                                                          "Выберите папку для сохранения извлеченного файла",
                                                          QDir::homePath());
        }
    } else {
        // Если поле output пустое - выбираем папку
        outputDir = QFileDialog::getExistingDirectory(this,
                                                      "Выберите папку для сохранения извлеченного файла",
                                                      QDir::homePath());
    }

    if (outputDir.isEmpty()) {
        ui->logs->setText("Отменено: не выбрана папка для сохранения");
        return;
    }

    ui->logs->setText("Папка для сохранения: " + outputDir);
    ui->progressBar->setValue(20);

    BitSettings settings;
    settings.rBits = ui->spinBox_R->value();
    settings.gBits = ui->spinBox_G->value();
    settings.bBits = ui->spinBox_B->value();

    ui->logs->setText("Настройки битов загружены");
    ui->progressBar->setValue(30);

    Steganographer steg;
    ui->progressBar->setValue(40);

    bool exit_code = steg.decode(stegoImagePath, outputDir, settings);

    ui->progressBar->setValue(100);

    if (!exit_code) {
        ui->logs->setText("Декодирование завершилось с ошибкой. Проверьте настройки");
    } else {
        ui->logs->setText("Декодирование успешно завершено");

        QPixmap pixmap(stegoImagePath);
        ui->res->setPixmap(pixmap.scaled(ui->res->size(),
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}
