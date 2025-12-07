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

    BitSettings settings;
    settings.rBits = ui->spinBox_R->value();
    settings.gBits = ui->spinBox_G->value();
    settings.bBits = ui->spinBox_B->value();

    ui->logs->setText("Настройки битов загружены");
    ui->progressBar->setValue(20);

    Steganographer steg;

    ui->progressBar->setValue(30);

    bool exit_code = steg.decode(ui->input->toPlainText(), ui->output->toPlainText(), settings);

    ui->progressBar->setValue(100);

    if (!exit_code) {
        ui->logs->setText("Декодирование завершилось с ошибкой. Проверьте настройки");
    } else {
        ui->logs->setText("Декодирование успешно завершено");

        QPixmap pixmap(ui->input->toPlainText());
        ui->res->setPixmap(pixmap.scaled(ui->res->size(),
                                             Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

}

MainWindow::~MainWindow()
{
    delete ui;
}
