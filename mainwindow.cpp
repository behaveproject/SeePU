/*
 * Copyright (c) 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the
 * GNU General Public License v3.0 only (GPL-3.0-only)
 * which accompanies this distribution, and is available at
 * https://www.gnu.org/licenses/gpl-3.0.en.html
 *
 * Author : Thomas Zaragoza
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chartfactorymanager.h"
#include "notificationmanager.h"
#include "titlebarwidget.h"
#include "applicationpaths.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setCentralWidget(ui->centralwidget);

    // Set the application icon
    exeDirPath = ApplicationPaths::appDir();
    QString imagePath_ = ApplicationPaths::image("Icon.ico");
    QIcon iconApp(imagePath_);
    QApplication::setWindowIcon(iconApp);

    Configuration config;

    forced_feedback = config.getBooleanValue("Forced_feedback");
    no_feedback = config.getBooleanValue("Monitoring_only");
    metaphorType = config.getValue("Metaphor_type");

    // Initialize NotificationManager
    NotificationManager& notificationManager = NotificationManager::getInstance(config);
    connect(&notificationManager, &NotificationManager::signalShow, this, &MainWindow::unhideWindow);
    connect(&notificationManager, &NotificationManager::quitApplication, this, &MainWindow::quitApplication);

    cfm = std::make_unique<ChartFactoryManager>(config, &notificationManager);

    if(!config.getBooleanValue("Monitoring_only"))
    {
        // Set window size and position to bottom right corner
        QScreen *primaryScreen = QApplication::primaryScreen();
        QRect screenGeometry = primaryScreen->geometry();
        QRect availableGeometry = primaryScreen->availableGeometry();

        // Get the width and height of the screen
        int screenWidth = screenGeometry.width();
        int screenHeight = screenGeometry.height();

        // Calculate the new window size
        windowWidth = screenWidth / 4.5;   // Change back for monitor screens
        windowHeight = screenHeight / 4.5; // Change back for monitor screens
        //qDebug()<<"Window Width :"<<windowWidth<<">Window Height :"<<windowHeight;

        //windowWidth = screenWidth / 3.0;
        //windowHeight = screenHeight / 3.0;

        // Set the window position to the bottom-right corner
        int windowX = screenWidth - windowWidth;
        int windowY = screenHeight - windowHeight;

        // Adjust window position to account for the taskbar
        windowY -= primaryScreen->geometry().height() - availableGeometry.height();

        // Move the window to the calculated position
        move(windowX, windowY);

        // Create the window with the calculated initial size
        resize(windowWidth, windowHeight);

        // Set minimum and maximum sizes to enforce fixed size behavior
        setMinimumSize(windowWidth, windowHeight);
        setMaximumSize(2*windowWidth, 2*windowHeight);

        // Remove default title bar
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

        // Create an instance of TitleBarWidget
        TitleBarWidget *titleBarWidget = new TitleBarWidget(this,config);

        // Set TitleBarWidget as the menu widget of MainWindow
        setMenuWidget(titleBarWidget);

        if(config.getValue("Feedback_type")=="Injunctive")
        {
            ui->verticalLayout->removeWidget(ui->chartView);
            // Create a new QLabel for the image
            imageLabel = new QLabel(this);
            QString imagePath_ = ApplicationPaths::image("Off.png");
            QPixmap image(imagePath_);
            QPixmap scaledImage = image.scaledToWidth(windowWidth, Qt::SmoothTransformation);
            imageLabel->setAlignment(Qt::AlignCenter);
            imageLabel->setPixmap(scaledImage);
            imageLabel->setAutoFillBackground(false);
            ui->verticalLayout->addWidget(imageLabel);
            ui->centralwidget->setStyleSheet("background-color: #f0f0f0;");
        }
        else if(config.getValue("Feedback_type")=="Metaphor")
        {
            // Remove the existing chart view from the layout
            ui->verticalLayout->removeWidget(ui->chartView);

            // Create a widget to hold the image container and the text label
            QWidget* metaphorWidget = new QWidget(this);
            metaphorWidget->resize(windowWidth, windowHeight);

            // Create a vertical layout to hold the grid layout and the label
            QVBoxLayout* mainLayout = new QVBoxLayout(metaphorWidget);

            // Create a grid layout for the images
            QGridLayout* gridLayout = new QGridLayout();
            mainLayout->addLayout(gridLayout);
            this->GL = gridLayout;
            this->GL->setSpacing(5);

            // Create a label for displaying the total consumption
            QLabel* totalConsumptionLabel = new QLabel("Total Consumption: 0 mWh", metaphorWidget);
            this->metaphorLabel = totalConsumptionLabel;
            totalConsumptionLabel->setAlignment(Qt::AlignCenter); // Center-align the text

            // Add the label to the main layout at the bottom
            mainLayout->addWidget(totalConsumptionLabel);

            // Set the metaphor widget as the central widget
            setCentralWidget(metaphorWidget);

            ui->centralwidget->setStyleSheet("background-color: #f0f0f0;");

            // Calculate the available width and height for the image container
            int availableWidth = metaphorWidget->width(); // Adjust for any margins or spacing
            int availableHeight = metaphorWidget->height() - totalConsumptionLabel->height() - 45; // Adjusted fo title widget margin

            // Set the size of the image container to fill the available width and height
            //qDebug()<<"Metaphor widget width:"<<metaphorWidget->width()<<"Metaphor widget height:"<<metaphorWidget->height();
            //qDebug()<<"Available width:"<<availableWidth<<"Available height:"<<availableHeight;
            //qDebug()<<"Label height:"<<totalConsumptionLabel->height();

            // Load the image
            QString defaultImagePath = ApplicationPaths::image("metaphor/None.png");
            QPixmap defaultImage(defaultImagePath);

            QLabel *imageLabel = new QLabel();
            QPixmap scaledImage = defaultImage.scaledToHeight(qMin(availableHeight, availableWidth), Qt::SmoothTransformation);
            imageLabel->setPixmap(scaledImage);
            gridLayout->addWidget(imageLabel,0,0, Qt::AlignCenter);
        }
        else
        {
            QChartView *chartView = ui->chartView;
            chartView->setRenderHint(QPainter::Antialiasing);
            chartView->setVisible(true);
            chartView->setChart(cfm->getChartFactory()->getChart());
        }
        connect(cfm.get(), &ChartFactoryManager::cpuUsageStateChanged, this, &MainWindow::handleCPUUsageStateChanged);
        connect(cfm.get(), &ChartFactoryManager::metaphorUpdate, this, &MainWindow::metaphorUpdateImage);
    }
    connect(cfm.get(), &ChartFactoryManager::reloadRequested, this, &MainWindow::reloadApplication);
}

MainWindow::~MainWindow()
{
    qDebug() << "Feedback ending";
    time_t currentTime = time(nullptr);
    std::string event = std::to_string(currentTime) + ";Feedback ending\n";
    send_data_to_output("eventLog",event);
    delete ui;
}

void MainWindow::metaphorUpdateImage(double consumption)
{
    this->totalConsumption+=consumption;
    int energySmurfSlaveThreshold = 2400;
    std::string consumptionSlaveStr = std::to_string(this->totalConsumption/energySmurfSlaveThreshold);
    QString consumptionSlaveQStr = QString::fromStdString(consumptionSlaveStr);
    if(totalConsumption<10000)
    {
        std::string consumptionStr = std::to_string(this->totalConsumption);
        QString consumptionQStr = QString::fromStdString(consumptionStr);
        this->metaphorLabel->setText("Total Consumption : <b>"+consumptionQStr+"</b> mWh or <b>"+consumptionSlaveQStr+"</b> smurf energy slaves.");
    }
    else
    {
        std::string consumptionStr = std::to_string(this->totalConsumption/1000);
        QString consumptionQStr = QString::fromStdString(consumptionStr);
        this->metaphorLabel->setText("Total Consumption : <b>"+consumptionQStr+"</b> Wh or <b>"+consumptionSlaveQStr+"</b> smurf energy slaves.");
    }
    if(this->metaphorType=="Slave")
    {
        if((static_cast<int>(totalConsumption)/energySmurfSlaveThreshold)>this->numImages)
        {
            // Clear the existing items from the grid layout
            QLayoutItem *child;
            while ((child = this->GL->takeAt(0)) != nullptr)
            {
                delete child->widget(); // Remove the widget from the layout and delete it
                delete child;           // Delete the layout item
            }

            qDebug()<<"Adding an image to the metaphor grid";
            this->numImages++;

            // Calculate the number of rows and columns for the grid layout
            int numRows = std::ceil(std::sqrt(this->numImages)); // Rounded up square root
            int numColumns = std::ceil(static_cast<double>(this->numImages) / numRows);

            // Load the image
            QString imagePath = ApplicationPaths::image("metaphor/robot.png");
            QPixmap image(imagePath);

            // Calculate the size of the grid cell
            int cellWidth = this->GL->parentWidget()->width() / numColumns;
            int cellHeight = (this->GL->parentWidget()->height() - 75) / numRows;

            // Add images to the grid layout
            for (int i = 0; i < this->numImages; ++i)
            {
                // Create a QLabel to display the scaled image
                QLabel *imageLabel = new QLabel();
                QPixmap scaledImage = image.scaledToHeight(qMin(cellHeight, cellWidth), Qt::SmoothTransformation);
                imageLabel->setPixmap(scaledImage);
                this->GL->addWidget(imageLabel, i / numColumns, i % numColumns, Qt::AlignCenter);
            }
        }
    }
}

void MainWindow::handleCPUUsageStateChanged(int state)
{
    QString imagePath_;
    switch(state) {
    case 0:
        imagePath_ = ApplicationPaths::image("Go.png");
        break;
    case 1:
        imagePath_ = ApplicationPaths::image("Slow.png");
        break;
    case 2:
        imagePath_ = ApplicationPaths::image("Stop.png");
        break;
    default:
        imagePath_ = ApplicationPaths::image("Off.png");
        break;
    }
    QPixmap image(imagePath_);
    QPixmap scaledImage = image.scaledToWidth(windowWidth, Qt::SmoothTransformation);
    imageLabel->setPixmap(scaledImage);
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) {
        if(!(forced_feedback || no_feedback))
        {
            // Check if the window state has changed
            if (this->windowState() & Qt::WindowMinimized) {
                time_t currentTime = time(nullptr);
                qDebug() << "Feedback window minimized - change event";
                std::string event = std::to_string(currentTime) + ";Feedback window minimized\n";
                send_data_to_output("eventLog",event);
            } else{
                time_t currentTime = time(nullptr);
                qDebug() << "Feedback window maximized";
                std::string event = std::to_string(currentTime) + ";Feedback window maximized\n";
                send_data_to_output("eventLog",event);
            }
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::reloadApplication()
{
    qDebug() << "Reloading application";

    // Close the current instance of the application
    close();

    // Get the application executable file path
    QString program = QCoreApplication::applicationFilePath();

    // Start a new instance of the application with a command-line argument indicating reload
    QStringList arguments = QCoreApplication::arguments();
    arguments.append("--reload");
    QProcess::startDetached(program, arguments);

    // Exit the current instance of the application
    QCoreApplication::exit(0);

    qDebug() << "Done reloading";
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if(shouldIgnoreCloseEvent){}
    else
    {
        if(!(forced_feedback || no_feedback))
        {
            qDebug() << "Feedback window minimized - close event";
            time_t currentTime = time(nullptr);
            std::string event2 = std::to_string(currentTime) + ";Feedback window minimized\n";
            send_data_to_output("eventLog",event2);
            hide();
        }
        event->ignore();
    }
}

void MainWindow::unhideWindow()
{
    if (isHidden())
    {
        if(!(forced_feedback || no_feedback))
        {
            time_t currentTime = time(nullptr);
            qDebug() << "Feedback window maximized - open event";
            std::string event = std::to_string(currentTime) + ";Feedback window maximized\n";
            send_data_to_output("eventLog",event);
            show();
        }
    }
}

void MainWindow::quitApplication()
{
    shouldIgnoreCloseEvent = true;
    qApp->quit();
}
