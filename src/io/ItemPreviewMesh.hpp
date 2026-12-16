#pragma once
#include "core/Geometry.hpp"
#include <QImage>
#include <QJsonObject>
#include <QString>
namespace studio {
// Preview geometry from the supplied item's actual PNG silhouette. Never used
// for export: Java renders the real synchronized ItemStack and item model.
class ItemPreviewMesh final {
public:
    static bool appendGenerated(Geometry& mesh,const QImage& image,
                                const std::string& texture,QString& error);
    static bool applyDisplay(Geometry& mesh,const QJsonObject& display,
                             const QString& context,QString& error);
};
}
