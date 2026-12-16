#include "ItemPreviewMesh.hpp"
#include <QJsonArray>
#include <QMatrix4x4>
#include <QVector3D>
#include <algorithm>
#include <cmath>

namespace studio {
bool ItemPreviewMesh::appendGenerated(Geometry& mesh,const QImage& image,
                                      const std::string& texture,QString& error){
    if(image.isNull()||image.width()>256||image.height()>256){
        error="Generated item preview requires a single PNG frame no larger than 256 x 256";
        return false;
    }
    const int w=image.width(),h=image.height();
    const std::size_t first=mesh.triangles.size();
    constexpr float back=7.5f/16.f,front=8.5f/16.f;
    auto quad=[&](QVector3D a,QVector3D b,QVector3D c,QVector3D d,
                  QVector3D normal,std::array<std::array<float,2>,4> uv){
        const QVector3D p[]{a,b,c,d};
        for(int i:{0,1,2,0,2,3}){
            mesh.triangles.push_back({p[i].x(),p[i].y(),p[i].z(),1,1,1,
                normal.x(),normal.y(),normal.z(),uv[i][0],uv[i][1]});
        }
    };
    const std::array<std::array<float,2>,4> rect{{{0,1},{1,1},{1,0},{0,0}}};
    quad({0,0,front},{1,0,front},{1,1,front},{0,1,front},{0,0,1},rect);
    // PNG U is reversed on the back to keep the same physical silhouette.
    quad({1,0,back},{0,0,back},{0,1,back},{1,1,back},{0,0,-1},
         {{{1,1},{0,1},{0,0},{1,0}}});
    auto solid=[&](int x,int y){return x>=0&&y>=0&&x<w&&y<h&&qAlpha(image.pixel(x,y))>0;};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        if(!solid(x,y))continue;
        const float x0=float(x)/w,x1=float(x+1)/w,y0=1.f-float(y+1)/h,y1=1.f-float(y)/h;
        // Pixel-center sampling prevents neighboring transparent texels leaking
        // onto thin extruded edges with nearest-neighbor filtering.
        const float u=(x+.5f)/w,v=(y+.5f)/h;
        const std::array<std::array<float,2>,4> edge{{{u,v},{u,v},{u,v},{u,v}}};
        if(!solid(x-1,y))quad({x0,y0,back},{x0,y0,front},{x0,y1,front},{x0,y1,back},{-1,0,0},edge);
        if(!solid(x+1,y))quad({x1,y0,front},{x1,y0,back},{x1,y1,back},{x1,y1,front},{1,0,0},edge);
        if(!solid(x,y-1))quad({x0,y1,front},{x1,y1,front},{x1,y1,back},{x0,y1,back},{0,1,0},edge);
        if(!solid(x,y+1))quad({x0,y0,back},{x1,y0,back},{x1,y0,front},{x0,y0,front},{0,-1,0},edge);
        if(mesh.triangles.size()>196608){error="Generated item exceeds preview face budget";return false;}
    }
    mesh.draws.push_back({first,mesh.triangles.size()-first,texture,"",true});
    ++mesh.visibleObjects;error.clear();return true;
}
bool ItemPreviewMesh::applyDisplay(Geometry& mesh,const QJsonObject& display,
                                   const QString& context,QString& error){
    QMatrix4x4 transform;
    // ItemRenderer NONE does not apply a model display transform. FIXED and
    // GROUND use their inherited JSON transform, then center the baked model.
    if(context!="none"){
        if(context!="fixed"&&context!="ground"){error="Unsupported item display context";return false;}
        const auto raw=display.value(context);
        if(!raw.isUndefined()&&!raw.isObject()){error="Invalid item display transform";return false;}
        const auto data=raw.toObject();
        auto vector=[&](const char* name,QVector3D fallback,bool& ok){
            if(!data.contains(name))return fallback;
            const auto a=data.value(name).toArray();
            if(a.size()!=3){ok=false;return fallback;}
            for(const auto& v:a)if(!v.isDouble()||!std::isfinite(v.toDouble())){ok=false;return fallback;}
            return QVector3D(float(a[0].toDouble()),float(a[1].toDouble()),float(a[2].toDouble()));
        };
        bool ok=true;
        auto position=vector("translation",{},ok)/16.f;
        const auto rotation=vector("rotation",{},ok);
        auto scale=vector("scale",{1,1,1},ok);
        if(!ok){error="Item display transform needs finite three-value vectors";return false;}
        for(int axis=0;axis<3;++axis){
            position[axis]=std::clamp(position[axis],-5.f,5.f);
            scale[axis]=std::clamp(scale[axis],-4.f,4.f);
        }
        transform.translate(position);
        transform.rotate(rotation.x(),1,0,0);
        transform.rotate(rotation.y(),0,1,0);
        transform.rotate(rotation.z(),0,0,1);
        transform.scale(scale);
    }
    transform.translate(-.5f,-.5f,-.5f);
    const QMatrix3x3 normals=transform.normalMatrix();
    for(auto& v:mesh.triangles){
        const auto p=transform.map(QVector3D(v.x,v.y,v.z));
        QVector3D n(normals(0,0)*v.nx+normals(0,1)*v.ny+normals(0,2)*v.nz,
                    normals(1,0)*v.nx+normals(1,1)*v.ny+normals(1,2)*v.nz,
                    normals(2,0)*v.nx+normals(2,1)*v.ny+normals(2,2)*v.nz);
        n.normalize();v.x=p.x();v.y=p.y();v.z=p.z();v.nx=n.x();v.ny=n.y();v.nz=n.z();
    }
    error.clear();return true;
}
}
