#include "ui/Viewport.hpp"
#include "ui/UvEditor.hpp"
#include <QApplication>
#include <QWheelEvent>
#include <QLineF>
#include <QImage>
#include <QBuffer>
#include <QColor>
#include <QSignalSpy>
#include <QSurfaceFormat>
#include <QtTest/QTest>
#include <cassert>
#include <iostream>
#include <cmath>

int main(int argc,char** argv) {
    QSurfaceFormat format;format.setVersion(3,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    auto project=studio::makeProject("Gizmo test",{6,4,6});
    project.parts.push_back(studio::makeBox(project,{{2,1,2},{3,2,3}}));
    studio::Viewport viewport;
    studio::BuildOptions options;options.showConstruction=false;options.showFormed=true;options.selectedPart=0;
    viewport.resize(760,620);
    viewport.setScene(project,options);
    viewport.resetCamera();viewport.setCameraPreset(1);viewport.setTool('w');
    viewport.setGridStep(1.0/16.0);viewport.show();
    if(!QTest::qWaitForWindowExposed(&viewport,7000))return 1;
    QTest::qWait(150);
    if(!viewport.rendererReady())return 2;
    QSignalSpy begin(&viewport,&studio::Viewport::beginEdit);
    QSignalSpy moved(&viewport,&studio::Viewport::deltaEdit);
    QSignalSpy end(&viewport,&studio::Viewport::endEdit);
    const QPoint center=viewport.gizmoCenterOnScreen().toPoint();
    // The white center handle moves freely in the camera-facing plane.
    const QPoint translated=center+QPoint(90,64);
    QTest::mousePress(&viewport,Qt::LeftButton,Qt::NoModifier,center);
    QTest::mouseMove(&viewport,translated,35);
    QTest::mouseRelease(&viewport,Qt::LeftButton,Qt::NoModifier,translated);
    if(begin.count()!=1 || moved.count()<1 || end.count()!=1){
        std::cerr<<"Free move signals missing: "<<begin.count()<<"/"<<moved.count()<<"/"<<end.count()<<"\n";
        return 3;
    }
    bool movedHorizontal=false;
    for(const auto& args:moved){
        if(args.size()!=3)return 4;
        const auto axis=char(args[1].toInt());
        if(axis=='x'||axis=='z')movedHorizontal=true;
    }
    if(!movedHorizontal)return 5;
    // Import a real PNG into the model, then exercise its GPU texture path.
    QImage pixels(16,16,QImage::Format_RGBA8888);
    for(int y=0;y<16;y++)for(int x=0;x<16;x++)
        pixels.setPixelColor(x,y,((x/4+y/4)%2)?QColor("#da6541"):QColor("#55ca84"));
    QByteArray png;QBuffer pngStream(&png);pngStream.open(QIODevice::WriteOnly);
    if(!pixels.save(&pngStream,"PNG"))return 9;
    project.textures["textures/qa_checker.png"]=png.toBase64().toStdString();
    project.parts.front().texture="textures/qa_checker.png";
    viewport.invalidateTextures();viewport.setScene(project,options);
    viewport.setTool('w');
    QTest::qWait(300);
    const QImage textured=viewport.grabFramebuffer();
    if(textured.isNull())return 10;
    if(argc>1 && !textured.save(QString::fromLocal8Bit(argv[1])))return 11;
    // Build navigation: frame active layer, orbit follows the drag, screen
    // panning is exact even in fixed views, and cursor zoom keeps its anchor.
    studio::BuildOptions buildOptions;
    buildOptions.showFormed=false;buildOptions.showConstruction=true;buildOptions.layer=0;
    viewport.setScene(project,buildOptions);viewport.setCameraPreset(0);viewport.resetCamera();
    QTest::qWait(100);
    const studio::Vec3 centerOfLayer{3,.5,3};
    const QPointF screenCenter(viewport.width()*.5,viewport.height()*.5);
    auto closePoint=[](QPointF a,QPointF b,double tolerance=1.5){return QLineF(a,b).length()<tolerance;};
    if(!closePoint(viewport.projectPoint(centerOfLayer),screenCenter)){
        std::cerr<<"Build frame is not centered on active layer\n";return 12;
    }
    const studio::Vec3 frontOfTarget{3+2*std::sin(.7),.5,3+2*std::cos(.7)};
    const QPointF initial=viewport.projectPoint(frontOfTarget);
    const QPoint start=screenCenter.toPoint(),finish=start+QPoint(55,0);
    QTest::mousePress(&viewport,Qt::LeftButton,Qt::NoModifier,start);
    QTest::mouseMove(&viewport,finish,25);
    QTest::mouseRelease(&viewport,Qt::LeftButton,Qt::NoModifier,finish);
    QTest::qWait(80);
    if(viewport.projectPoint(frontOfTarget).x()<=initial.x()||
       !closePoint(viewport.projectPoint(centerOfLayer),screenCenter)){
        std::cerr<<"Orbit does not follow horizontal drag or keep its target\n";return 13;
    }
    for(int preset=0;preset<4;++preset){
        viewport.setCameraPreset(preset);viewport.resetCamera();QTest::qWait(60);
        const QPointF before=viewport.projectPoint(centerOfLayer);
        const QPoint move(72+preset*3,46+preset*2);
        QTest::mouseMove(&viewport,start,10);
        QTest::mousePress(&viewport,Qt::RightButton,Qt::NoModifier,start);
        QTest::mouseMove(&viewport,start+move,25);
        QTest::mouseRelease(&viewport,Qt::RightButton,Qt::NoModifier,start+move);
        QTest::qWait(70);
        if(!closePoint(viewport.projectPoint(centerOfLayer),before+QPointF(move))){
            std::cerr<<"Pan failed to follow screen axes in preset "<<preset<<"\n";return 14;
        }
    }
    viewport.setCameraPreset(1);viewport.resetCamera();QTest::qWait(70);
    const studio::Vec3 anchor{4,.5,4};
    const QPointF cursor=viewport.projectPoint(anchor);
    const QPointF beforeZoom=viewport.projectPoint(centerOfLayer);
    QWheelEvent wheel(cursor,viewport.mapToGlobal(cursor.toPoint()),QPoint(),QPoint(0,120),
                      Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    QApplication::sendEvent(&viewport,&wheel);QTest::qWait(70);
    if(!closePoint(viewport.projectPoint(anchor),cursor)||
       QLineF(viewport.projectPoint(centerOfLayer),cursor).length()<=QLineF(beforeZoom,cursor).length()){
        std::cerr<<"Cursor-anchored zoom failed\n";return 15;
    }
    // A left drag in a fixed view must pan without snapping back to perspective.
    const QPointF beforeFixed=viewport.projectPoint(anchor);
    QSignalSpy presetChanges(&viewport,&studio::Viewport::cameraPresetChanged);
    QTest::mousePress(&viewport,Qt::LeftButton,Qt::NoModifier,start);
    QTest::mouseMove(&viewport,start+QPoint(30,25),25);
    QTest::mouseRelease(&viewport,Qt::LeftButton,Qt::NoModifier,start+QPoint(30,25));
    QTest::qWait(70);
    if(presetChanges.count()!=0||!closePoint(viewport.projectPoint(anchor),beforeFixed+QPointF(30,25))){
        std::cerr<<"Fixed view unexpectedly rotated instead of panning\n";return 16;
    }
    if(begin.count()!=1||end.count()!=1){std::cerr<<"Camera navigation started a geometry edit\n";return 17;}
    std::cout<<"Build orbit, camera-plane pan, all fixed views and cursor zoom: OK\n";
    viewport.close();
    // Dragging inside the UV selection modifies tile coordinates at pixel precision.
    studio::UvEditor uv;
    uv.resize(320,320);uv.setRect({0.10,0.10,0.50,0.50});
    uv.show();
    if(!QTest::qWaitForWindowExposed(&uv,7000))return 6;
    QSignalSpy changes(&uv,&studio::UvEditor::rectChanged);
    QTest::mousePress(&uv,Qt::LeftButton,Qt::NoModifier,QPoint(100,100));
    QTest::mouseMove(&uv,QPoint(125,126),30);
    QTest::mouseRelease(&uv,Qt::LeftButton,Qt::NoModifier,QPoint(125,126));
    if(changes.count()==0)return 7;
    const auto now=uv.uv();
    if(now[0]<=0.10||now[1]<=0.10)return 8;
    std::cout<<"Real GPU gizmo drag and UV canvas pointer interaction: OK\n";
    return 0;
}
