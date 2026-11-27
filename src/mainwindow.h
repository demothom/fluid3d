#ifndef MAINWINDOW_H
#define MAINWINDOW_H

//#define USE_TOOLBAR

#include <QtGui>
#include <QCheckBox>
#include <QToolBar>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDockWidget>
#include <QGridLayout>
#include "glwidget.h"

#define OPTION_ICON_PATH ":/options.png"

class MainWindow : public QMainWindow
{
    Q_OBJECT
    
public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();
public slots:
    void setFps(int val);
    void setExt(int val);
    void colorChanged();
    void showOptions();
    void setDevice(QString dev);

protected:
    void createToolBar();
    void createTools();
    void createStatusBar();
    void createDockWidget();
    void setStatusBarText();

    void keyPressEvent(QKeyEvent *event);

    GLWidget *mainWidget;

    QToolBar *toolBar;
    QCheckBox *staticForceCheckbox, *macCormackCheckbox, *simulateCheckbox,
        *mipCheckbox, *rotateDataCheckbox, *staticUpvecCheckbox;
    QPushButton *clearButton, *optionsButton;
    QStatusBar *statusBar;
    QLabel *statusBarLabel, *jacobiLabel, *dampingLabel, *bouyancyLabel;
    QSpinBox *jacobiSpinbox;
    QDoubleSpinBox *dampingSpinbox, *bouyancySpinbox;
    QDoubleSpinBox *ceColors[2][3];
    QRadioButton *black, *white, *back;
    QSlider *simsizeSlider;

    QVector<float> colors[2];

    QDockWidget *optionsWidget;
    QGridLayout *optionsLayout;

    int fps, ext;
    QString device;
};

#endif // MAINWINDOW_H
