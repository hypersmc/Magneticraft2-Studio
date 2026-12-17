#pragma once
#include <QJsonObject>
#include <QMap>
#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QTableWidget;

namespace studio {
// Edits the existing runtime JSON. Preview item IDs and progress stay outside
// the exported scene: gameplay provides the real synchronized values.
class ItemProgressEditor final : public QWidget {
    Q_OBJECT
public:
    explicit ItemProgressEditor(QWidget* parent=nullptr);
    void setDocument(const QString& machine,const QJsonObject& manifest,
                     const QJsonObject& scene,const QString& component);
    QMap<QString,double> scalars() const;
    QMap<QString,QString> items() const { return items_; }
    void setPreviewMetadata(const QJsonObject& metadata);
    QJsonObject previewMetadata() const;
    void advance(double elapsed,bool running,bool overloaded);
    void resetPreview(const QString& machine);
    void setPreviewProgress(double value);
    bool hasProgress() const;
    // May be reparented by the host workspace so the progress playhead stays
    // visible while the larger item/keyframe inspector scrolls.
    QWidget* transportWidget() const { return transport_; }
    QWidget* keysWidget() const {return keysPanel_;}
signals:
    void documentEdited(const QJsonObject& manifest,const QJsonObject& scene);
    void previewChanged(bool assetsChanged);
    void componentCreated(const QString& id);
private:
    void applyItem();
    void applyTrack();
    void loadTrack();
    void setKeys(const QJsonArray& keys);
    void showError(const QString& error);
    void refreshRepresentative();
    QString ensureBinding(QJsonObject& manifest,const QString& map,const QString& physical);
    QString ensureProgressInput(QJsonObject& manifest,QJsonObject& scene,const QString& physical);
    bool submit(const QJsonObject& manifest,const QJsonObject& scene);
    QString machine_,component_;
    QJsonObject manifest_,scene_;
    QMap<QString,QString> items_;
    QComboBox *itemChannel_,*context_,*parent_,*tracks_,*scalar_,*when_,*representativeChannel_;
    QDoubleSpinBox *offset_[3]{},*rotation_[3]{},*scale_,*progress_,*rate_;
    QSlider* slider_;
    QWidget* transport_=nullptr;
    QWidget* keysPanel_=nullptr;
    QTableWidget* keys_;
    QLabel *status_,*capabilities_;
    QLineEdit* representative_;
    QPushButton *applyItem_,*applyTrack_;
    bool updating_=false;
};
}
