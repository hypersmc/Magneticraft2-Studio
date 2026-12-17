#pragma once
#include "core/Geometry.hpp"
#include <QJsonObject>
#include <QMap>
#include <QStringList>
#include <array>

namespace studio {
struct NativeMeshTriangle {
    QString alias;
    std::array<unsigned,3> indices;
};
struct NativeMesh {
    QJsonObject source; // Original document, including unknown optional metadata.
    std::vector<std::array<float,8>> vertices;
    std::vector<NativeMeshTriangle> triangles;
    QMap<QString,QString> materials;
    QString space, lighting;
    QStringList textureIds() const;
    Geometry previewGeometry() const;
};
// Identity bake only. Do not silently drop root transforms or custom parents.
bool importNativeMesh(const QJsonObject& json,NativeMesh& output,QString& error);
}
