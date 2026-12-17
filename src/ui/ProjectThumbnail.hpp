#pragma once
#include "core/Geometry.hpp"
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <algorithm>
#include <cmath>

namespace studio {
// Bounded, material-colour previews using the real authored geometry. No
// OpenGL context, texture lookup or machine simulation is needed on Home.
inline QPixmap projectThumbnail(const Project& project,QSize size={192,112}){
    QPixmap pix(size);pix.fill(Qt::transparent);
    const bool formed=!project.parts.empty();
    if((formed&&project.parts.size()>4000)||(!formed&&project.cells.size()>4000))return pix;
    BuildOptions opts;opts.showConstruction=!formed;opts.showFormed=formed;opts.showGrid=false;
    const auto mesh=buildGeometry(project,opts);
    struct Face{QPolygonF polygon;double depth;QColor color;};
    std::vector<Face> faces;
    QRectF bounds;bool first=true;
    for(std::size_t i=0;i+5<mesh.triangles.size();i+=6){
        const auto& v=mesh.triangles[i];
        const double facing=v.nx*0.58+v.ny*0.57+v.nz*0.58;
        if(facing<=0.001)continue;
        Face f;f.depth=0;
        for(int j:{0,1,2,5}){
            const auto& pt=mesh.triangles[i+j];
            QPointF s((pt.x-pt.z)*0.82, (pt.x+pt.z)*0.40-pt.y);
            f.polygon<<s;
            f.depth+=(pt.x+pt.z)*0.58+pt.y*0.57;
            QRectF point(s-QPointF(.0001,.0001),QSizeF(.0002,.0002));
            bounds=first?point:bounds.united(point);first=false;
        }
        const double shade=0.63+0.37*std::clamp(facing,0.0,1.0);
        f.color=QColor::fromRgbF(std::clamp(v.r*shade,0.0,1.0),std::clamp(v.g*shade,0.0,1.0),std::clamp(v.b*shade,0.0,1.0));
        faces.push_back(std::move(f));
    }
    if(faces.empty())return pix;
    std::sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){return a.depth<b.depth;});
    const double scale=std::min((size.width()-16)/std::max(.01,bounds.width()),(size.height()-12)/std::max(.01,bounds.height()));
    QPainter painter(&pix);painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(size.width()/2.0,size.height()/2.0);painter.scale(scale,scale);painter.translate(-bounds.center());
    for(const auto& face:faces){painter.setBrush(face.color);QPen pen(face.color.darker(110));pen.setCosmetic(true);pen.setWidthF(.5);painter.setPen(pen);painter.drawPolygon(face.polygon);}
    return pix;
}
}
