#pragma once
#include "core/Geometry.hpp"
#include "io/RigTransforms.hpp"

#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QOpenGLTexture>
#include <QImage>
#include <map>
#include <QPoint>
#include <QThreadPool>
#include <QTimer>

#include <atomic>

class QPainter;
class QLabel;
class QResizeEvent;
#include <memory>
#include <mutex>

namespace studio {

class GizmoOverlay;
class Viewport final : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    friend class GizmoOverlay;
    Q_OBJECT
public:
    explicit Viewport(QWidget* parent=nullptr);
    ~Viewport() override;
    void setScene(const Project& p,BuildOptions options);
    void invalidateTextures(); // Called when switching project or replacing embedded PNG data.
    void setRigModels(const std::map<std::string,Geometry>& models,
                      const std::map<std::string,std::string>& textures,
                      const std::map<std::string,double>& beltRepeats={});
    void setRigPose(const RigPose& pose);
    void setRigVisible(bool visible); // Share model viewport without destroying cached meshes.
    void clearRig();
    void frameRig();
    void resetCamera();
    void focusSelected(); // Zoom/orbit around the active cuboid, preserving camera orientation.
    void setSelection(int index);
    void setAxis(char axis);
    void setTool(char tool); // V = Select, B = Draw, W = Move, E = Rotate, R = Resize
    void setWorkPlane(double y);
    void setDrawHeight(double height);
    void setGridStep(double step);
    void setCameraPreset(int preset); // 0 perspective, 1 top, 2 front, 3 right
    void setSolidPreview(bool solid){solidPreview_=solid;update();}
    bool solidPreview() const{return solidPreview_;}
    bool rendererReady() const { return glReady_; }
    QPointF gizmoCenterOnScreen() const;
    QPointF projectPoint(Vec3 worldPoint) const; // Current view projection, also used by gizmos.
signals:
    void partSelected(int index);
    void beginEdit();
    void deltaEdit(double amount,char axis,char tool);
    void endEdit();
    void boxDrawn(double startX,double startZ,double endX,double endZ);
    void axisPicked(char axis);
    void cameraPresetChanged(int preset);
protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w,int h) override;
    void resizeEvent(QResizeEvent* event) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
private:
    struct MeshMailbox {
        std::mutex mutex;
        std::atomic<std::uint64_t> generation{0};
        std::shared_ptr<Geometry> ready;
        std::uint64_t readyGeneration=0;
    };
    void rebuildAsync();
    void pollResults();
    void updateCameraMatrices();
    double worldUnitsPerPixel(double distance) const;
    void panCamera(QPointF pixels);
    int pickPart(const QPoint& at) const;

    void uploadBuffers();
    void uploadRigBuffers();
    QOpenGLTexture* getTexture(const std::string& id,const std::string& material);
    void drawBuffer(QOpenGLBuffer& buffer, const std::vector<Vertex>& verts,GLenum primitive);
    bool workPlaneAt(const QPoint& screen,Vec3& point) const;
    char gizmoAt(const QPoint& screen) const;
    double gizmoLength() const;
    bool screenOnPlane(const QPoint& screen,Vec3 center,Vec3 normal,Vec3& result) const;
    Vec3 handlePlane(char handle) const;
    void beginHandleDrag(char handle,const QPoint& mouse);
    void drawModelOverlay(QPainter& painter);
    void updateHud();

    Project document_;
    BuildOptions options_;
    std::shared_ptr<MeshMailbox> mailbox_;
    QThreadPool pool_;
    QTimer poll_;
    Geometry mesh_;
    struct RigGpuModel {
        QOpenGLBuffer vertices{QOpenGLBuffer::VertexBuffer};
        std::vector<TextureDraw> draws;
        GLsizei count=0;
    };
    std::map<std::string,Geometry> rigSourceMeshes_;
    std::map<std::string,std::unique_ptr<RigGpuModel>> rigGpuMeshes_;
    RigPose rigPose_;
    std::map<std::string,std::string> rigTextures_; // Independent from authored project PNGs.
    bool rigVisible_=false;
    std::map<std::string,double> rigBeltRepeats_;
    bool rigGpuDirty_=false;
    struct CachedTexture { std::size_t signature=0;std::unique_ptr<QOpenGLTexture> gpu; };
    std::map<std::string,CachedTexture> textureCache_;
    bool texturesDirty_=false;
    bool dirtyGpu_=true;
    bool glReady_=false;
    QOpenGLShaderProgram shader_;
    QOpenGLVertexArrayObject vao_;
    QOpenGLBuffer solid_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer lines_{QOpenGLBuffer::VertexBuffer};
    GizmoOverlay* overlay_=nullptr;
    QLabel* hud_=nullptr;
    QLabel* help_=nullptr;
    QMatrix4x4 mvp_;
    QMatrix4x4 view_;
    QMatrix4x4 projection_;
    QPoint lastMouse_;
    QPoint gestureStart_;
    Qt::MouseButton gestureButton_=Qt::NoButton;
    bool cameraMoved_=false;
    bool deselectOnClick_=false;
    bool orbiting_=false;
    bool panning_=false;
    bool transforming_=false;
    bool drawing_=false;
    bool selecting_=false;
    bool hasDrawPreview_=false;
    Vec3 drawStart_{};
    Vec3 drawEnd_{};
    double workPlane_=0.0;
    double drawHeight_=1.0;
    double gridStep_=1.0/16.0;
    int cameraPreset_=0;
    bool solidPreview_=false;
    double dragAccum_=0;
    double emittedDrag_=0;
    QPoint dragMouseStart_;
    Vec3 dragPivot_{};
    Vec3 dragAnchor_{};
    Vec3 dragSent_{};
    Vec3 dragPlaneNormal_{};
    char dragHandle_=0;
    bool dragHasAnchor_=false;
    double distance_=12;
    double yaw_=0.8, pitch_=0.55;
    QVector3D target_{2.5f,1.0f,2.5f};
    char activeAxis_='x';
    char activeTool_='v';
};

} // namespace studio
