#include "NativeMesh.hpp"
#include <QJsonArray>
#include <QRegularExpression>
#include <QSet>
#include <cmath>
#include <utility>

namespace studio {
namespace {
bool fail(QString& error,const QString& message){error=message;return false;}
bool number(const QJsonValue& value,double& n){
    if(!value.isDouble())return false;
    n=value.toDouble();return std::isfinite(n);
}
QString resolve(QString alias,const QJsonObject& textures){
    QSet<QString> seen;
    while(true){
        if(seen.contains(alias))return {};
        seen.insert(alias);
        const auto value=textures.value(alias);
        if(!value.isString())return {};
        auto id=value.toString();
        if(id.startsWith('#')){alias=id.mid(1);continue;}
        if(!id.contains(':'))id.prepend("minecraft:");
        static const QRegularExpression resource("^[a-z0-9_.-]+:[a-z0-9_./-]+$");
        return resource.match(id).hasMatch()&&!id.contains("..")?id:QString{};
    }
}
}
bool importNativeMesh(const QJsonObject& json,NativeMesh& output,QString& error){
    error.clear();
    NativeMesh mesh;
    if(json.value("loader")!="magneticraft2:mesh" || !json.value("mesh_format").isDouble() ||
       json.value("mesh_format").toDouble()!=1 || json.value("units")!="blocks")
        return fail(error,"Expected magneticraft2:mesh format 1 in block units");
    if(json.contains("parent")||json.contains("transform")||json.contains("elements"))
        return fail(error,"Native mesh parent/root transforms or mixed elements are not supported in identity preview");
    mesh.space=json.value("space").toString();
    if(mesh.space!="component"&&mesh.space!="block")return fail(error,"Expected space=block or component");
    mesh.lighting=json.contains("lighting")?json.value("lighting").toString():"normal";
    if(mesh.lighting!="normal"&&mesh.lighting!="unlit")return fail(error,"Expected lighting=normal or unlit");
    const auto vertices=json.value("vertices").toArray(),triangles=json.value("triangles").toArray();
    if(vertices.isEmpty()||vertices.size()>65536||triangles.isEmpty()||triangles.size()>32768)
        return fail(error,"Vertex/triangle count exceeds native mesh limits or is empty");
    mesh.vertices.reserve(std::size_t(vertices.size()));
    for(qsizetype i=0;i<vertices.size();++i){
        const auto row=vertices[i].toArray();
        if(row.size()!=8)return fail(error,QString("Vertex %1 must have 8 fields").arg(i));
        std::array<float,8> v{};
        for(int j=0;j<8;++j){
            double n;
            const double lo=j<3?(mesh.space=="block"?0:-64):j<5?0:-1;
            const double hi=j<3?(mesh.space=="block"?1:64):1;
            if(!number(row[j],n)||n<lo||n>hi)
                return fail(error,QString("Vertex %1 field %2 outside bounds").arg(i).arg(j));
            v[j]=float(n);
        }
        // Java computes these products and sums in float before widening.
        const float length=v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
        if(std::abs(double(length)-1)>0.002)return fail(error,QString("Vertex %1 normal is not unit length").arg(i));
        mesh.vertices.push_back(v);
    }
    const auto textures=json.value("textures").toObject();
    static const QRegularExpression aliasPattern("^[a-z0-9_]+$");
    mesh.triangles.reserve(std::size_t(triangles.size()));
    for(qsizetype i=0;i<triangles.size();++i){
        const auto row=triangles[i].toArray();
        if(row.size()!=4)return fail(error,QString("Triangle %1 must have 4 fields").arg(i));
        NativeMeshTriangle triangle{row[0].toString(),{}};
        if(!aliasPattern.match(triangle.alias).hasMatch())return fail(error,"Invalid triangle material alias");
        if(!mesh.materials.contains(triangle.alias)){
            const auto texture=resolve(triangle.alias,textures);
            if(texture.isEmpty())return fail(error,"Missing or invalid mesh texture alias: "+triangle.alias);
            mesh.materials.insert(triangle.alias,texture);
        }
        for(int j=0;j<3;++j){
            double n;
            if(!number(row[j+1],n)||n<0||n>=vertices.size()||std::floor(n)!=n)
                return fail(error,QString("Triangle %1 index outside bounds").arg(i));
            triangle.indices[j]=unsigned(n);
        }
        const auto& p=mesh.vertices[triangle.indices[0]];
        const auto& q=mesh.vertices[triangle.indices[1]];
        const auto& r=mesh.vertices[triangle.indices[2]];
        const double ux=q[0]-p[0],uy=q[1]-p[1],uz=q[2]-p[2];
        const double vx=r[0]-p[0],vy=r[1]-p[1],vz=r[2]-p[2];
        const double nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
        if(nx*nx+ny*ny+nz*nz<=1e-20)return fail(error,QString("Degenerate triangle %1").arg(i));
        for(const auto* v:{&p,&q,&r})
            if(nx*(*v)[5]+ny*(*v)[6]+nz*(*v)[7]<=0)
                return fail(error,QString("Triangle %1 normal disagrees with winding").arg(i));
        // Identity bake also checks area in float arithmetic.
        const float bx=(q[1]-p[1])*(r[2]-p[2])-(q[2]-p[2])*(r[1]-p[1]);
        const float by=(q[2]-p[2])*(r[0]-p[0])-(q[0]-p[0])*(r[2]-p[2]);
        const float bz=(q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0]);
        if(bx*bx+by*by+bz*bz<=1e-20f)return fail(error,QString("Collapsed baked triangle %1").arg(i));
        mesh.triangles.push_back(triangle);
    }
    mesh.source=json;
    output=std::move(mesh);
    return true;
}
QStringList NativeMesh::textureIds() const{
    QStringList values=materials.values();values.removeDuplicates();values.sort();return values;
}
Geometry NativeMesh::previewGeometry() const{
    Geometry mesh;mesh.visibleObjects=1;mesh.triangles.reserve(triangles.size()*3);
    for(const auto& triangle:triangles){
        const auto texture=materials.value(triangle.alias).toStdString();
        if(mesh.draws.empty()||mesh.draws.back().texture!=texture)
            mesh.draws.push_back({mesh.triangles.size(),0,texture,"",true,lighting=="unlit",true});
        for(auto index:triangle.indices){
            const auto& v=vertices[index];
            mesh.triangles.push_back({v[0],v[1],v[2],1,1,1,v[5],v[6],v[7],v[3],v[4]});
        }
        mesh.draws.back().count+=3;
    }
    return mesh;
}
}
