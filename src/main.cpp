#include "ui/MainWindow.hpp"
#include "ui/Viewport.hpp"
#include "ui/Theme.hpp"

#include <QApplication>
#include <QFileInfo>
#include <QFont>
#include <QPalette>
#include <QPixmap>
#include <QIcon>
#include <QSettings>
#include <QStyleFactory>
#include <QTimer>
#include <QDebug>
#include <QSurfaceFormat>

int main(int argc,char** argv) {
    QSurfaceFormat format;
    format.setVersion(3,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("Magneticraft2");
    QCoreApplication::setApplicationName("Magneticraft2-Studio");
    QCoreApplication::setApplicationVersion("0.7.0-alpha");
    app.setStyle(QStyleFactory::create("Fusion"));
    QFont font=app.font();font.setPointSize(10);app.setFont(font);
    QPalette pal=app.palette();
    pal.setColor(QPalette::Window,QColor("#202b35"));
    pal.setColor(QPalette::WindowText,QColor("#dce4ec"));
    pal.setColor(QPalette::Base,QColor("#19232c"));
    pal.setColor(QPalette::AlternateBase,QColor("#1b252e"));
    pal.setColor(QPalette::Text,QColor("#e4ebf1"));
    pal.setColor(QPalette::Button,QColor("#303e4b"));
    pal.setColor(QPalette::ButtonText,QColor("#e4ebf1"));
    pal.setColor(QPalette::Highlight,QColor("#8c6347"));
    pal.setColor(QPalette::HighlightedText,Qt::white);
    pal.setColor(QPalette::ToolTipBase,QColor("#303e4b"));
    pal.setColor(QPalette::ToolTipText,Qt::white);
    pal.setColor(QPalette::Disabled,QPalette::Text,QColor("#747b82"));
    app.setPalette(pal);
    app.setStyleSheet(studio::editorStyle);
    app.setWindowIcon(QIcon(":/studio/ui/gear.png"));
    studio::MainWindow window;
    bool smoke=false;
    bool homeSmoke=false;
    bool openedProject=false;
    QString screenshot;
    bool sampleWasher=false;
    for(int i=1;i<argc;i++){
        const QString argument=QString::fromLocal8Bit(argv[i]);
        if(argument=="--smoke")smoke=true;
        else if(argument=="--home-smoke")homeSmoke=true;
        else if(argument=="--sample-washer")sampleWasher=true;
        else if(argument=="--screenshot" && i+1<argc)screenshot=QString::fromLocal8Bit(argv[++i]);
        else if(QFileInfo::exists(argument)){window.openPath(argument);openedProject=true;}
    }
    if(sampleWasher && !window.openOreWasherReference())return 7;
    else if(smoke && !sampleWasher && !openedProject)window.openExample("workshop");
    window.show();
    if(homeSmoke){
        QTimer::singleShot(700,&app,[&](){
            if(!window.isAtHome()){qCritical("Studio did not open at the Start page");app.exit(6);return;}
            if(!screenshot.isEmpty() && !window.grab().save(screenshot)){
                qCritical("Failed to capture the Start page");app.exit(5);return;
            }
            app.exit(0);
        });
    }
    if(smoke) {
        QTimer::singleShot(1600,&app,[&](){
            const auto* viewport=window.findChild<studio::Viewport*>();
            if(!viewport || !viewport->isValid() || !viewport->rendererReady()){
                qCritical("Native OpenGL 3.3 viewport failed startup smoke test");
                app.exit(4);return;
            }
            if(!screenshot.isEmpty() && !window.grab().save(screenshot)){
                qCritical("Failed to save native GUI preview screenshot");
                app.exit(5);return;
            }
            qInfo("Native Qt 6 / OpenGL 3.3 startup smoke test passed");
            // The imported reference is intentionally an unsaved document.
            // QApplication::quit() can invoke the normal save-confirmation
            // workflow; smoke verification must exit without opening dialogs.
            app.exit(0);
        });
    }
    const int code=app.exec();
    qInfo("Studio: Qt event loop returned with code %d",code);
    return code;
}
