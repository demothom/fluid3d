#include "mainwindow.h"

float fireColor[2][4] =
    { {0.f, -0.4f, -1.f, 1.f},
      {1.4f, 1.4f, 1.f, 1.f}};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    qsrand((QTime::currentTime()).msec());
    setFocusPolicy(Qt::StrongFocus);
    mainWidget = new GLWidget(this);
    fps = 60;
    ext = SIMSIZE;
    device = QString();

    colors[0] = QVector<float>(4);
    colors[1] = QVector<float>(4);

    for(int i = 0; i < 2; i++)
        for(int j = 0; j < 4; j++)
            colors[i][j] = fireColor[i][j];

    createStatusBar();
    createTools();
#ifdef USE_TOOLBAR
    createToolBar();
#endif
    createDockWidget();

    connect(mainWidget, SIGNAL(showFps(int)), this, SLOT(setFps(int)));
    connect(mainWidget, SIGNAL(clDevice(QString)), this, SLOT(setDevice(QString)));
//    connect(mainWidget, SIGNAL(errorSignal()), this, SLOT(close()));

    setStatusBar(statusBar);
    setCentralWidget(mainWidget);
    addDockWidget(Qt::LeftDockWidgetArea, optionsWidget);
    resize(WIDTH, HEIGHT);
}

MainWindow::~MainWindow()
{
    delete mainWidget;
}

void MainWindow::colorChanged()
{
//    Q_UNUSED(val);

    for(int i = 0; i < 2; i++)
        for(int j = 0; j < 3; j++)
            colors[i][j] = ceColors[i][j]->value();


    QVector4D c0 = QVector4D(colors[0][0], colors[0][1], colors[0][2], colors[0][3]);
    QVector4D c1 = QVector4D(colors[1][0], colors[1][1], colors[1][2], colors[1][3]);
    QVector4D bg;
    if(black->isChecked())      bg = QVector4D(0.f, 0.f, 0.f, 1.f);
    else if(white->isChecked()) bg = QVector4D(1.f, 1.f, 1.f, 1.f);
    else                        bg = QVector4D(c0);
    mainWidget->setColor(c0, c1, bg);
}

void MainWindow::showOptions()
{
    optionsWidget->setVisible(!optionsWidget->isVisible());
}

void MainWindow::setDevice(QString dev)
{
    device = QString(dev);
}

void MainWindow::createToolBar()
{
    toolBar = new QToolBar(this);

    toolBar->addWidget(clearButton);
    toolBar->addWidget(staticForceCheckbox);
    toolBar->addWidget(macCormackCheckbox);
    toolBar->addWidget(mipCheckbox);
    toolBar->addWidget(simulateCheckbox);
    toolBar->addWidget(jacobiSpinbox);
    toolBar->addWidget(jacobiLabel);
    toolBar->addWidget(dampingSpinbox);
    toolBar->addWidget(dampingLabel);
    toolBar->addWidget(rotateDataCheckbox);

    addToolBar(toolBar);
}

void MainWindow::createTools()
{
    staticForceCheckbox = new QCheckBox(tr("static force"), this);

    macCormackCheckbox = new QCheckBox(tr("macCormack"), this);
    macCormackCheckbox->setChecked(true);

    mipCheckbox = new QCheckBox(tr("mip"), this);
    mipCheckbox->setChecked(true);

    rotateDataCheckbox = new QCheckBox(tr("rotate data"), this);
    rotateDataCheckbox->setChecked(true);

    staticUpvecCheckbox = new QCheckBox(tr("static upvec"));

    jacobiSpinbox = new QSpinBox(this);
    jacobiSpinbox->setValue(JACOBI_STEPS);
    jacobiSpinbox->setSingleStep(1);
    jacobiLabel = new QLabel(tr("jacobi steps"), this);

    dampingSpinbox = new QDoubleSpinBox(this);
    dampingSpinbox->setValue(1.5f);
    dampingSpinbox->setSingleStep(.1f);
    dampingSpinbox->setRange(-5.f, 50.f);
    dampingLabel = new QLabel(tr("damping %"), this);

    bouyancySpinbox = new QDoubleSpinBox(this);
    bouyancySpinbox->setValue(1.f);
    bouyancySpinbox->setSingleStep(0.01f);
    bouyancySpinbox->setRange(-4.f, 4.f);
    bouyancyLabel = new QLabel(tr("bouyancy"), this);

    simulateCheckbox = new QCheckBox(tr("&simulate"), this);
    simulateCheckbox->setChecked(true);

    clearButton = new QPushButton(tr("&clear"), this);


    for(int i = 0; i < 2; i++) {
        for(int j = 0; j < 3; j++) {
            ceColors[i][j] = new QDoubleSpinBox(this);
            ceColors[i][j]->setRange(-3.f, 3.f);
            ceColors[i][j]->setValue(colors[i][j]);
            ceColors[i][j]->setSingleStep(0.01f);
            connect(ceColors[i][j], SIGNAL(valueChanged(double)), this, SLOT(colorChanged()));
        }
    }

    black = new QRadioButton(tr("black"), this);
    white = new QRadioButton(tr("white"), this);
    back  = new QRadioButton(tr("back"), this);
    black->setChecked(true);

    simsizeSlider = new QSlider(Qt::Horizontal);
    simsizeSlider->setRange(0, 3);
    simsizeSlider->setPageStep(1);

    connect(staticForceCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setStaticForce(bool)));
    connect(macCormackCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setMacCormack(bool)));
    connect(mipCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setMip(bool)));
    connect(rotateDataCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setRotateData(bool)));
    connect(staticUpvecCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setStaticUpvec(bool)));
    connect(jacobiSpinbox, SIGNAL(valueChanged(int)), mainWidget, SLOT(setJacobi(int)));
    connect(dampingSpinbox, SIGNAL(valueChanged(double)), mainWidget, SLOT(setDamping(double)));
    connect(bouyancySpinbox, SIGNAL(valueChanged(double)), mainWidget, SLOT(setBouyancy(double)));
    connect(simulateCheckbox, SIGNAL(clicked(bool)), mainWidget, SLOT(setSimulate(bool)));
    connect(clearButton, SIGNAL(clicked()), mainWidget, SLOT(setClear()));
    connect(black, SIGNAL(toggled(bool)), this, SLOT(colorChanged()));
    connect(white, SIGNAL(toggled(bool)), this, SLOT(colorChanged()));
    connect(back, SIGNAL(toggled(bool)), this, SLOT(colorChanged()));
    connect(simsizeSlider, SIGNAL(valueChanged(int)), mainWidget, SLOT(setSimSize(int)));
    connect(simsizeSlider, SIGNAL(valueChanged(int)), this, SLOT(setExt(int)));
}

void MainWindow::createStatusBar()
{

    statusBar = new QStatusBar(this);
    statusBarLabel = new QLabel(this);
    statusBarLabel->setMinimumWidth(256);
    optionsButton = new QPushButton(QIcon(OPTION_ICON_PATH), tr(""), this);
    optionsButton->setMaximumSize(24, 24);
    connect(optionsButton, SIGNAL(clicked()), this, SLOT(showOptions()));

    statusBar->addWidget(optionsButton);
    statusBar->addWidget(statusBarLabel);

    setStatusBarText();
}

void MainWindow::setStatusBarText()
{
    statusBarLabel->setText(tr("FPS: %1 | simulation size: %2 x %2 x %2 | Device: %3").arg(fps).arg(ext).arg(device));
}

void MainWindow::createDockWidget()
{
    QWidget *tmp = new QWidget(this);

    optionsWidget = new QDockWidget("Options", this);
    optionsLayout = new QGridLayout(tmp);


    int row = 0;
    QLabel *c0Label = new QLabel(tr("back"), tmp);
    optionsLayout->addWidget(c0Label, row, 0, 1, 1);
    QLabel *c1Label = new QLabel(tr("front"), tmp);
    optionsLayout->addWidget(c1Label, row++, 1, 1, 1);
    QLabel *redLabel =   new QLabel(tr("red"), tmp);
    QLabel *greenLabel = new QLabel(tr("green"), tmp);
    QLabel *blueLabel =  new QLabel(tr("blue"), tmp);
    optionsLayout->addWidget(redLabel,   row++, 2, 1, 1);
    optionsLayout->addWidget(greenLabel, row++, 2, 1, 1);
    optionsLayout->addWidget(blueLabel,  row++, 2, 1, 1);

    for(int i = 0; i < 2; i++)
        for(int j = 0; j < 3; j++)
            optionsLayout->addWidget(ceColors[i][j], j + 1, i);

    optionsLayout->addWidget(black, row, 0, 1, 1);
    optionsLayout->addWidget(white, row, 1, 1, 1);
    optionsLayout->addWidget(back,  row++, 2, 1, 1);

#ifndef USE_TOOLBAR
//    int row = 5;

    optionsLayout->addWidget(staticForceCheckbox, row++, 0, 1, 3);

    optionsLayout->addWidget(macCormackCheckbox,  row++, 0, 1, 3);

    optionsLayout->addWidget(mipCheckbox,         row++, 0, 1, 3);

    optionsLayout->addWidget(rotateDataCheckbox,  row++, 0, 1, 3);

    optionsLayout->addWidget(staticUpvecCheckbox, row++, 0, 1, 3);

    optionsLayout->addWidget(jacobiSpinbox,       row, 0, 1, 1);
    optionsLayout->addWidget(jacobiLabel,         row++, 1, 1, 2);

    optionsLayout->addWidget(dampingSpinbox,      row, 0, 1, 1);
    optionsLayout->addWidget(dampingLabel,        row++, 1, 1, 2);

    optionsLayout->addWidget(bouyancySpinbox,     row, 0, 1, 1);
    optionsLayout->addWidget(bouyancyLabel,       row++, 1, 1, 2);

    optionsLayout->addWidget(simulateCheckbox,    row++, 0, 1, 3);

    optionsLayout->addWidget(clearButton,         row++, 0, 1, 3);

    optionsLayout->addWidget(simsizeSlider,       row++, 0, 1, 3);

#endif
    optionsLayout->setSizeConstraint(QLayout::SetFixedSize);

    tmp->setLayout(optionsLayout);
    optionsWidget->setWidget(tmp);
}

void MainWindow::setFps(int val)
{
    fps = val;
    setStatusBarText();
}

void MainWindow::setExt(int val)
{
    ext = 64 * (val + 1);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_C) clearButton->click();
    if(event->key() == Qt::Key_E) optionsButton->click();
    if(event->key() == Qt::Key_F) staticForceCheckbox->click();
    if(event->key() == Qt::Key_I) mipCheckbox->click();
    if(event->key() == Qt::Key_M) macCormackCheckbox->click();
    if(event->key() == Qt::Key_R) rotateDataCheckbox->click();
    if(event->key() == Qt::Key_P
            || event->key() == Qt::Key_S)
        simulateCheckbox->click();
}
