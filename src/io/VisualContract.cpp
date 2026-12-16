#include "VisualContract.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QVector3D>
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace studio {
namespace {
bool fail(QString& error,const QString& explanation){error=explanation;return false;}
bool id(const QString& s,bool dotted=false){
    static const QRegularExpression simple("^[a-z][a-z0-9_]*$");
    static const QRegularExpression dot("^[a-z][a-z0-9_.]*$");
    return s.size()<=128&&(dotted?dot:simple).match(s).hasMatch();
}
bool resource(const QString& s){
    static const QRegularExpression re("^[a-z0-9_.-]+:[a-z0-9_./-]+$");
    return s.size()<=255 && !s.contains("..") && re.match(s).hasMatch();
}
bool str(const QJsonValue& v){return v.isString();}
bool num(const QJsonValue& v,double lim){
    return v.isDouble()&&std::isfinite(v.toDouble())&&std::abs(v.toDouble())<=lim;
}
bool vec(const QJsonValue& v,double limit=256){
    if(!v.isArray()||v.toArray().size()!=3)return false;
    for(const auto& n:v.toArray())if(!num(n,limit))return false;
    return true;
}
QVector3D xyz(const QJsonValue& v){
    const auto a=v.toArray();
    return {float(a[0].toDouble()),float(a[1].toDouble()),float(a[2].toDouble())};
}
bool axis(const QJsonValue& value,bool positiveOnly=false){
    if(value.isString()) {
        const auto s=value.toString();
        if(s=="x"||s=="y"||s=="z")return true;
        return !positiveOnly&&(s=="-x"||s=="-y"||s=="-z");
    }
    if(positiveOnly||!vec(value))return false;
    auto a=value.toArray();
    const int count=int(a[0].toDouble()!=0)+int(a[1].toDouble()!=0)+int(a[2].toDouble()!=0);
    return count==1 && (std::abs(a[0].toDouble())==1||
                         std::abs(a[1].toDouble())==1||std::abs(a[2].toDouble())==1);
}
bool condition(const QString& s){
    return s=="always"||s=="running"||s=="stopped"||s=="overloaded"||s=="worn";
}
bool object(const QJsonObject& source,const QString& field){
    return source.contains(field)&&source.value(field).isObject();
}
bool integerOne(const QJsonObject& o,const QString& name){
    return o.value(name).isDouble()&&o.value(name).toDouble()==1.0;
}
QJsonArray triple(const QVector3D& v){return {double(v.x()),double(v.y()),double(v.z())};}
bool writeFile(const QString& path,const QJsonObject& json,QString& error){
    const QFileInfo info(path);
    if(!QDir().mkpath(info.absolutePath()))return fail(error,"Cannot create resource directory: "+info.absolutePath());
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly))return fail(error,file.errorString());
    const QByteArray bytes=QJsonDocument(json).toJson(QJsonDocument::Indented);
    if(file.write(bytes)!=bytes.size()){error=file.errorString();file.cancelWriting();return false;}
    if(!file.commit())return fail(error,file.errorString());
    return true;
}
QMap<QString,QStringList> physicalAngles(){
    return {
        {"bronze_forge_hammer",{}},
        {"bronze_mechanical_lathe",{"mechanical_input","spindle"}},
        {"mechanical_sifter",{"mechanical_input"}},
        {"primitive_grinder",{"mechanical_input"}},
        {"mechanical_ore_washer",{"trommel"}},
        {"bronze_stamp_mill",{"mechanical_input","output_shaft"}},
        {"rotary_ore_classifier",{"drum"}}
    };
}
QMap<QString,QStringList> physicalIntegers(){
    return {{"mechanical_sifter",{"sifter.wear_stage"}},
            {"bronze_stamp_mill",{"stamp_mill.wear_stage"}},
            {"rotary_ore_classifier",{"classifier.wear_stage"}}};
}
QMap<QString,QStringList> physicalScalars(){
    return {{"bronze_forge_hammer",{"process"}}};
}
QMap<QString,QStringList> physicalItems(){
    return {{"bronze_forge_hammer",{"workpiece","output"}}};
}
QStringList mandatory(const QString& machine){
    if(machine=="bronze_forge_hammer")return {"workpiece"};
    if(machine=="bronze_mechanical_lathe")return {"input_rotor","input_output_rotor"};
    if(machine=="primitive_grinder")return {"input_axle","grinding_rotor"};
    if(machine=="mechanical_ore_washer")return {"drum"};
    if(machine=="rotary_ore_classifier")return {"drum_rear","drum_middle","drum_front"};
    if(machine=="mechanical_sifter")return {"sieve_crank","sieve_rod","sieve_follower","sieve_carriage"};
    if(machine=="bronze_stamp_mill")
      return QString("gearbox_frame cross_bearing side_lower_mount input_coupler input_shaft input_spindle "
          "input_bevel output_bevel lower_spindle lower_drive_shaft lower_shaft_tip lower_pulley "
          "upper_pulley upper_shaft_start upper_shaft_zero upper_shaft_middle upper_shaft_end upper_shaft_tip")
          .split(' ',Qt::SkipEmptyParts);
    return {};
}
QStringList stampHeads(){
    return QString("plate_left plate_middle plate_right cam_left cam_middle cam_right "
                   "hammer_left hammer_middle hammer_right").split(' ');
}
bool isActive(const QString& w,bool running,bool overloaded,bool worn){
    return w=="always"||(w=="running"&&running)||(w=="stopped"&&!running)
        ||(w=="overloaded"&&overloaded)||(w=="worn"&&worn);
}
int priority(const QString& when){
    if(when=="overloaded")return 5;
    if(when=="worn")return 4;
    if(when=="running")return 3;
    if(when=="stopped")return 2;
    return 1;
}
// Estimate the same physical tangent/arc segmentation the Java BeltPath uses;
// Java may reject additional numerical degeneracies, so export warns to test
// belt previews in Minecraft before claiming identical tessellation.
double estimatedBeltTiles(const QJsonObject& b){
    const QVector3D a=xyz(b.value("start_center")),z=xyz(b.value("end_center"));
    const QVector3D run=(z-a).normalized();
    const QString axis=b.value("rotation_axis").toString();
    const QVector3D axisVector=axis=="x"?QVector3D(1,0,0)
          :axis=="y"?QVector3D(0,1,0):QVector3D(0,0,1);
    const QVector3D side=QVector3D::crossProduct(axisVector,run).normalized();
    const double d=double((z-a).length()),r=b.value("start_radius").toDouble(),
          R=b.value("end_radius").toDouble(),delta=(r-R)/d;
    const double tangent=std::sqrt(std::max(0.0,1.0-delta*delta));
    const QVector3D top=(run*float(delta)+side*float(tangent)).normalized();
    const QVector3D bottom=(run*float(delta)-side*float(tangent)).normalized();
    const double straight=2.0*std::sqrt(d*d-(r-R)*(r-R));
    auto dot=[](QVector3D x,QVector3D y){return double(QVector3D::dotProduct(x,y));};
    auto radial=[&](double angle){return run*float(std::cos(angle))+side*float(std::sin(angle));};
    auto arc=[&](QVector3D from,QVector3D to,QVector3D outward,double radius){
        const double a0=std::atan2(dot(from,side),dot(from,run)),
             a1=std::atan2(dot(to,side),dot(to,run));
        double shortDelta=a1-a0;
        const double pi=3.141592653589793;
        while(shortDelta<=-pi)shortDelta+=2*pi;
        while(shortDelta>pi)shortDelta-=2*pi;
        const double longDelta=shortDelta>=0?shortDelta-2*pi:shortDelta+2*pi;
        const double scoreShort=dot(radial(a0+shortDelta*0.5),outward);
        const double scoreLong=dot(radial(a0+longDelta*0.5),outward);
        const double span=scoreLong>scoreShort?longDelta:shortDelta;
        const int segments=std::max(4,int(std::ceil(16*std::abs(span)/pi)));
        const double length=2*radius*std::sin(std::abs(span)/(2*segments))*segments;
        return std::pair<int,double>(segments,length);
    };
    const auto endArc=arc(top,bottom,run,R),startArc=arc(bottom,top,-run,r);
    const int segmentCount=2+endArc.first+startArc.first;
    const double distance=straight+endArc.second+startArc.second;
    return segmentCount+distance/b.value("texture_repeat").toDouble()+1.0;
}
}
QStringList VisualContract::availableAngles(const QString& machine){
    return physicalAngles().value(machine);
}
QStringList VisualContract::availableIntegers(const QString& machine){
    return physicalIntegers().value(machine);
}
QStringList VisualContract::availableScalars(const QString& machine){
    return physicalScalars().value(machine);
}
QStringList VisualContract::availableItems(const QString& machine){
    return physicalItems().value(machine);
}
QStringList VisualContract::availableStates(const QString& machine){
    if(!physicalAngles().contains(machine))return {};
    QStringList result{"running","stopped"};
    if(QStringList{"bronze_mechanical_lathe","mechanical_sifter","primitive_grinder",
                   "rotary_ore_classifier"}.contains(machine))result<<"overloaded";
    if(machine!="bronze_forge_hammer" && machine!="primitive_grinder")result<<"worn";
    return result;
}
bool VisualContract::parseObject(const QByteArray& bytes,QJsonObject& out,QString& error){
    if(bytes.size()>2*1024*1024)return fail(error,"JSON file exceeds 2 MiB");
    QJsonParseError parse;
    const auto doc=QJsonDocument::fromJson(bytes,&parse);
    if(parse.error!=QJsonParseError::NoError || !doc.isObject())
        return fail(error,"Invalid JSON object: "+parse.errorString());
    out=doc.object();error.clear();return true;
}
bool VisualContract::validateManifest(const QJsonObject& m,const QString& machine,QString& error){
    error.clear();
    if(m.value("format").toString()!="magneticraft2:machine_visual")
        return fail(error,"Expected machine_visuals format magneticraft2:machine_visual");
    if(!integerOne(m,"format_version"))return fail(error,"machine_visual format_version must be 1");
    if(!str(m.value("animation"))||!resource(m.value("animation").toString()))
        return fail(error,"machine_visual animation must be a namespace:path");
    if(!object(m,"angle_channels")||!object(m,"integer_channels"))
        return fail(error,"angle_channels and integer_channels must both be objects");
    for(const auto& field:{"angle_channels","integer_channels","scalar_channels","item_channels"}){
        if(m.contains(field) && !object(m,field))
            return fail(error,QString(field)+" must be an object");
        const auto channels=m.value(field).toObject();
        if(channels.size()>64)return fail(error,QString(field)+" exceeds 64 mappings");
        const bool integer=QString(field)=="integer_channels";
        for(auto it=channels.begin();it!=channels.end();++it){
            if(!id(it.key(),integer)||!str(it.value())||!id(it.value().toString(),integer))
                return fail(error,QString(field)+" has an invalid alias or source: "+it.key());
        }
    }
    if(!physicalAngles().contains(machine))
        return fail(error,"Machine ID is not implemented by a Java visual renderer: "+machine);
    const auto angles=m.value("angle_channels").toObject();
    for(auto it=angles.begin();it!=angles.end();++it)
        if(!availableAngles(machine).contains(it.value().toString()))
            return fail(error,"Java machine "+machine+" has no angle source "+it.value().toString());
    const auto ints=m.value("integer_channels").toObject();
    for(auto it=ints.begin();it!=ints.end();++it)
        if(!availableIntegers(machine).contains(it.value().toString()))
            return fail(error,"Java machine "+machine+" has no integer source "+it.value().toString());
    for(const auto& field:{"scalar_channels","item_channels"}){
        const auto channels=m.value(field).toObject();
        const auto available=QString(field)=="scalar_channels"?availableScalars(machine):availableItems(machine);
        for(auto it=channels.begin();it!=channels.end();++it)
            if(!available.contains(it.value().toString()))
                return fail(error,"Java machine "+machine+" has no "+QString(field)+" source "+it.value().toString());
    }
    return true;
}
bool VisualContract::validateScene(const QJsonObject& s,QString& error){
    error.clear();
    if(s.contains("format")&&s.value("format").toString()!="magneticraft2:visual_animation")
        return fail(error,"Unknown visual animation format");
    if(!integerOne(s,"format_version"))return fail(error,"visual_animation format_version must be 1");
    if(!object(s,"coordinate_system"))return fail(error,"Missing coordinate_system");
    const auto frame=s.value("coordinate_system").toObject();
    if(frame.value("units")!="blocks"||frame.value("origin")!="controller"||
       frame.value("reference_facing")!="south")
        return fail(error,"Coordinate system must be blocks/controller/south");
    if(!object(s,"components")||!object(s,"inputs")||!object(s,"animations"))
        return fail(error,"components, inputs, animations must be objects");
    const auto components=s.value("components").toObject(),
        inputs=s.value("inputs").toObject(),animations=s.value("animations").toObject();
    if(components.size()<1||components.size()>256||inputs.size()>64||animations.size()>128)
        return fail(error,"Scene exceeds component/input/animation count limits");
    QMap<QString,QString> parents;
    for(auto it=components.begin();it!=components.end();++it){
        const QString name=it.key();
        if(!id(name)||!it.value().isObject())return fail(error,"Invalid component "+name);
        const auto c=it.value().toObject();
        if(!vec(c.value("model_offset"))||!vec(c.value("pivot")))
            return fail(error,name+": model_offset and pivot require three finite block coordinates");
        if(c.contains("model")&&!c.value("model").isNull()&&
           (!str(c.value("model"))||!resource(c.value("model").toString())))
            return fail(error,name+": invalid model resource location");
        if(c.contains("parent")&&!c.value("parent").isNull()){
            if(!str(c.value("parent"))||!id(c.value("parent").toString()))
                return fail(error,name+": invalid parent");
            parents[name]=c.value("parent").toString();
        }
        if((c.contains("render_layer")&&!str(c.value("render_layer"))) ||
           (c.contains("visible_when")&&!str(c.value("visible_when"))))
            return fail(error,name+": render_layer / visible_when must be strings");
        if(c.contains("item")){
            if(!c.value("item").isObject())return fail(error,name+".item must be an object");
            if((c.contains("model")&&!c.value("model").isNull())||c.contains("model_variants"))
                return fail(error,name+": cannot combine a real item with model/model_variants");
            const auto item=c.value("item").toObject();
            if(!str(item.value("input"))||!id(item.value("input").toString()))
                return fail(error,name+".item.input must name an item channel alias");
            if(item.contains("display_context") && (!str(item.value("display_context")) ||
               !QStringList{"none","fixed","ground"}.contains(item.value("display_context").toString())))
                return fail(error,name+".item.display_context must be none, fixed or ground");
            if(item.contains("scale") && (!num(item.value("scale"),4)||item.value("scale").toDouble()<0.0625))
                return fail(error,name+".item.scale must be a uniform number in [1/16,4]");
            if(item.contains("rotation")&&!vec(item.value("rotation"),3600))
                return fail(error,name+".item.rotation needs three finite degree values in [-3600,3600]");
        }
        const auto layer=c.value("render_layer").toString("cutout");
        if(!QStringList{"solid","cutout","translucent"}.contains(layer))
            return fail(error,name+": invalid render_layer");
        if(!condition(c.value("visible_when").toString("always")))
            return fail(error,name+": invalid visible_when");
        if(c.contains("static_rotation")){
            if(!c.value("static_rotation").isObject())return fail(error,name+": malformed static_rotation");
            const auto r=c.value("static_rotation").toObject();
            if(!axis(r.value("axis"))||!num(r.value("degrees"),3600))
                return fail(error,name+": invalid static_rotation axis/degrees");
        }
        if(c.contains("model_variants")){
            if(!c.contains("model")||c.value("model").isNull()||
               !c.value("model_variants").isObject())return fail(error,name+": variants need a base model");
            const auto v=c.value("model_variants").toObject(),models=v.value("models").toObject();
            if(!str(v.value("source"))||!id(v.value("source").toString(),true)||
               !object(v,"models")||models.isEmpty()||models.size()>6)
                return fail(error,name+": invalid model_variants source/models");
            for(auto a=models.begin();a!=models.end();++a){
                bool ok=false;const int stage=a.key().toInt(&ok);
                if(!ok||stage<0||stage>5||QString::number(stage)!=a.key()||
                   !str(a.value())||!resource(a.value().toString()))
                    return fail(error,name+": invalid model variant stage/model "+a.key());
            }
        }
    }
    for(auto it=parents.begin();it!=parents.end();++it)
        if(!components.contains(it.value())||it.key()==it.value())
            return fail(error,"Unknown or self-parented component "+it.key());
    for(auto it=components.begin();it!=components.end();++it){
        QSet<QString> seen;QString node=it.key();int depth=0;
        while(!node.isEmpty()){
            if(seen.contains(node))return fail(error,"Component hierarchy cycle at "+node);
            seen.insert(node);node=parents.value(node);
            if(++depth>32)return fail(error,"Component hierarchy exceeds depth 32");
        }
    }
    for(auto it=inputs.begin();it!=inputs.end();++it){
        if(!id(it.key())||!it.value().isObject())return fail(error,"Invalid input "+it.key());
        const auto i=it.value().toObject();
        if((i.value("source")!="mechanical.visual_angle_degrees" &&
            i.value("source")!="machine.progress_normalized")||
           !str(i.value("module"))||!id(i.value("module").toString()))
            return fail(error,it.key()+": unsupported driver or invalid module alias");
    }
    QSet<QString> seenTracks;QSet<QString> mechanismRoles;
    int tracks=0;
    for(auto it=animations.begin();it!=animations.end();++it){
        if(!id(it.key())||!it.value().isObject())return fail(error,"Invalid animation "+it.key());
        const auto a=it.value().toObject();
        if(a.value("type")!="driven"||!a.value("tracks").isArray())
            return fail(error,it.key()+": only driven track arrays are supported");
        for(const auto& raw:a.value("tracks").toArray()){
            if(++tracks>512||!raw.isObject())return fail(error,"Invalid/too many animation tracks");
            const auto t=raw.toObject();
            const QString target=t.value("target").toString(),input=t.value("input").toString(),
                property=t.value("property").toString(),when=t.value("when").toString("always");
            if(!id(target)||!components.contains(target)||!id(input)||!inputs.contains(input))
                return fail(error,"Track references nonexistent target or input");
            if((t.contains("when")&&!str(t.value("when")))||!condition(when))
                return fail(error,"Invalid track condition for "+target);
            const QString source=inputs.value(input).toObject().value("source").toString();
            if(property=="transform_keyframes"){
                if(source!="machine.progress_normalized")
                    return fail(error,target+": transform_keyframes requires normalized processing progress");
                for(const auto& angleField:{"axis","distance","scale","phase_degrees","waveform","amplitude","bias"})
                    if(t.contains(angleField))return fail(error,target+": transform_keyframes cannot use "+angleField);
                if(t.contains("interpolation") && t.value("interpolation")!="linear")
                    return fail(error,target+": Java supports only linear progress interpolation");
                if(!t.value("keyframes").isArray())return fail(error,target+": keyframes must be an array");
                const auto keys=t.value("keyframes").toArray();
                if(keys.size()<2||keys.size()>32)return fail(error,target+": keyframes must contain 2..32 keys");
                double previous=-1;
                for(int k=0;k<keys.size();++k){
                    if(!keys[k].isObject())return fail(error,target+": keyframe must be an object");
                    const auto key=keys[k].toObject();
                    const auto time=key.value("time");
                    if(!num(time,1)||time.toDouble()<0||time.toDouble()<=previous)
                        return fail(error,target+": keyframe times must strictly increase within [0,1]");
                    if(!vec(key.value("position"),16))
                        return fail(error,target+": keyframe position requires three finite values within +/-16 blocks");
                    if(key.contains("rotation")&&!vec(key.value("rotation"),3600))
                        return fail(error,target+": keyframe rotation requires three finite values within +/-3600 degrees");
                    if(key.contains("interpolation")&&key.value("interpolation")!="linear")
                        return fail(error,target+": Java supports only linear progress interpolation");
                    previous=time.toDouble();
                }
                if(keys.first().toObject().value("time").toDouble()!=0 || previous!=1)
                    return fail(error,target+": keyframes must start at 0 and end at 1");
            }else if(property=="rotation"||property=="translation"){
                if(source!="mechanical.visual_angle_degrees")
                    return fail(error,target+": mechanical rotation/translation requires an angle input");
                if(!axis(t.value("axis"))||
                   !num(t.value("scale").isUndefined()?QJsonValue(1):t.value("scale"),128)||
                   !num(t.value("phase_degrees").isUndefined()?QJsonValue(0):t.value("phase_degrees"),3600))
                    return fail(error,"Invalid axis, scale or phase");
            }else return fail(error,"Unsupported track property "+property);
            const auto identity=target+"/"+property+"/"+when;
            if(seenTracks.contains(identity))return fail(error,"Duplicate driven track "+identity);
            seenTracks.insert(identity);
            if(property=="translation"){
                const double distance=t.value("distance").toDouble(),
                    bias=t.value("bias").toDouble(0),amplitude=t.value("amplitude").toDouble(1);
                if(!num(t.value("distance"),16)||
                   !num(t.value("bias").isUndefined()?QJsonValue(0):t.value("bias"),4)||
                   !num(t.value("amplitude").isUndefined()?QJsonValue(1):t.value("amplitude"),4)||
                   std::abs(distance)*(std::abs(bias)+std::abs(amplitude))>16||
                   !QStringList{"sine","cosine"}.contains(t.value("waveform").toString()))
                    return fail(error,"Invalid driven translation distance/bias/amplitude/waveform");
            }
        }
    }
    if(s.contains("mechanisms")&&!s.value("mechanisms").isObject())
        return fail(error,"mechanisms must be an object");
    const auto mechanisms=s.value("mechanisms").toObject();
    if(mechanisms.size()>16)return fail(error,"Too many mechanisms");
    for(auto it=mechanisms.begin();it!=mechanisms.end();++it){
        if(!id(it.key())||!it.value().isObject())return fail(error,"Invalid mechanism "+it.key());
        const auto m=it.value().toObject();
        if(m.value("type")!="slider_crank"||m.value("rotation_axis")!="x"||
           m.value("slide_axis")!="z"||!vec(m.value("center"))||
           (!inputs.contains(m.value("input").toString()) ||
            inputs.value(m.value("input").toString()).toObject().value("source")!="mechanical.visual_angle_degrees"))
            return fail(error,it.key()+": only x/z slider_crank with declared input is supported");
        const double radius=m.value("radius").toDouble(),length=m.value("rod_length").toDouble();
        if(!num(m.value("radius"),16)||!num(m.value("rod_length"),16)||
           radius<=0||radius>=length||
           !num(m.value("phase_degrees").isUndefined()?QJsonValue(0):m.value("phase_degrees"),3600))
            return fail(error,it.key()+": slider_crank needs 0 < radius < rod_length <= 16");
        if(!object(m,"parts"))return fail(error,it.key()+": missing mechanism parts");
        const auto roles=m.value("parts").toObject();
        for(const auto& role:{"crank","rod","follower","slider"}){
            const QString target=roles.value(role).toString();
            if(!str(roles.value(role))||!id(target)||!components.contains(target)||
               parents.contains(target)||mechanismRoles.contains(target))
                return fail(error,it.key()+": role "+role+" must use a distinct root component");
            if(seenTracks.contains(target+"/rotation/always")||seenTracks.contains(target+"/translation/always"))
                return fail(error,it.key()+": driven track conflicts with mechanism role "+target);
            for(const auto& state:{"running","stopped","overloaded","worn"}){
                if(seenTracks.contains(target+"/rotation/"+state)||seenTracks.contains(target+"/translation/"+state))
                    return fail(error,it.key()+": driven track conflicts with mechanism role "+target);
            }
            mechanismRoles.insert(target);
        }
    }
    if(s.contains("belt_loops")&&!s.value("belt_loops").isObject())
        return fail(error,"belt_loops must be an object");
    const auto belts=s.value("belt_loops").toObject();
    if(belts.size()>8)return fail(error,"Too many belt loops");
    double budget=0;
    for(auto it=belts.begin();it!=belts.end();++it){
        if(!id(it.key())||!it.value().isObject())return fail(error,"Invalid belt "+it.key());
        const auto b=it.value().toObject();
        const QString texture=b.value("texture").toString();
        if(b.value("type")!="open_belt"||!inputs.contains(b.value("input").toString())||
           inputs.value(b.value("input").toString()).toObject().value("source")!="mechanical.visual_angle_degrees"||
           !resource(texture)||!texture.section(':',1).startsWith("textures/")||!texture.endsWith(".png")||
           !vec(b.value("start_center"))||!vec(b.value("end_center"))||
           !axis(b.value("rotation_axis"),true))
            return fail(error,it.key()+": invalid belt input/texture/geometry");
        const double r=b.value("start_radius").toDouble(),R=b.value("end_radius").toDouble(),
            w=b.value("half_width").toDouble(),t=b.value("half_thickness").toDouble(),
            repeat=b.value("texture_repeat").toDouble();
        if(!num(b.value("start_radius"),4)||!num(b.value("end_radius"),4)||
           r<=0.03||R<=0.03||
           !num(b.value("drive_radius").isUndefined()?QJsonValue(r):b.value("drive_radius"),4)||
           b.value("drive_radius").toDouble(r)<=0||
           !num(b.value("half_width"),0.5)||w<=0||
           !num(b.value("half_thickness"),0.5)||t<=0||
           !num(b.value("texture_repeat"),4)||repeat<0.0625||
           2*w>repeat||2*t>repeat||
           !num(b.value("speed_scale").isUndefined()?QJsonValue(1):b.value("speed_scale"),16)||
           !num(b.value("texture_offset").isUndefined()?QJsonValue(0):b.value("texture_offset"),64))
            return fail(error,it.key()+": invalid belt radii/tile dimensions/speed");
        const QVector3D from=xyz(b.value("start_center")),to=xyz(b.value("end_center"));
        const double span=double((to-from).length());
        if(span<0.125||span>16||span<=std::abs(r-R))
            return fail(error,it.key()+": belt span/radii invalid");
        const QVector3D direction=(to-from).normalized();
        const QString ax=b.value("rotation_axis").toString();
        const QVector3D principal=ax=="x"?QVector3D(1,0,0):ax=="y"?QVector3D(0,1,0):QVector3D(0,0,1);
        if(QVector3D::crossProduct(principal,direction).lengthSquared()<0.0001)
            return fail(error,it.key()+": belt pulley axis is parallel to center line");
        const double tiles=estimatedBeltTiles(b);
        if(tiles>192||((budget+=tiles)>512))
            return fail(error,it.key()+": belt exceeds tessellation budget");
    }
    return true;
}
bool VisualContract::validatePair(const QString& machine,const QJsonObject& manifest,
                                  const QJsonObject& scene,QString& error,QStringList* warnings){
    if(warnings)warnings->clear();
    if(!validateManifest(manifest,machine,error)||!validateScene(scene,error))return false;
    const auto components=scene.value("components").toObject(),
        inputs=scene.value("inputs").toObject(),
        angles=manifest.value("angle_channels").toObject(),
        ints=manifest.value("integer_channels").toObject();
    for(auto it=inputs.begin();it!=inputs.end();++it){
        const QString alias=it.value().toObject().value("module").toString();
        const bool progress=it.value().toObject().value("source")=="machine.progress_normalized";
        const auto channels=progress?manifest.value("scalar_channels").toObject():angles;
        if(!channels.contains(alias))return fail(error,QString("Missing manifest %1 alias ").arg(progress?"scalar":"angle")+alias);
    }
    for(auto it=components.begin();it!=components.end();++it){
        const auto item=it.value().toObject().value("item").toObject();
        if(!item.isEmpty()&&!manifest.value("item_channels").toObject().contains(item.value("input").toString()))
            return fail(error,it.key()+": missing manifest item alias "+item.value("input").toString());
        const auto v=it.value().toObject().value("model_variants").toObject();
        if(!v.isEmpty()&&!ints.contains(v.value("source").toString()))
            return fail(error,"Missing manifest integer alias "+v.value("source").toString());
    }
    for(auto it=angles.begin();it!=angles.end();++it){
        bool used=false;
        for(auto input=inputs.begin();input!=inputs.end();++input)
            used|=input.value().toObject().value("module")==it.key();
        if(!used && warnings)warnings->append("Unused physical angle alias "+it.key()+"; Java still requires it");
    }
    for(const auto& required:mandatory(machine))
        if(!components.contains(required))return fail(error,"Machine "+machine+" requires component "+required);
    if(machine=="bronze_forge_hammer" && !components.value("workpiece").toObject().value("item").isObject())
        return fail(error,"Forge Hammer requires a real item on workpiece; otherwise Java renders its fallback workpiece");
    if(warnings){
        const auto states=availableStates(machine);
        QSet<QString> unused;
        for(auto it=components.begin();it!=components.end();++it){
            const auto when=it.value().toObject().value("visible_when").toString("always");
            if(when!="always"&&!states.contains(when))unused.insert(when);
        }
        const auto animations=scene.value("animations").toObject();
        for(auto a=animations.begin();a!=animations.end();++a)
            for(const auto& t:a.value().toObject().value("tracks").toArray()){
                const auto when=t.toObject().value("when").toString("always");
                if(when!="always"&&!states.contains(when))unused.insert(when);
            }
        for(const auto& state:unused)warnings->append(machine+" Java renderer does not expose state "+state+"; its condition never matches");
    }
    if(machine=="mechanical_sifter"){
        const auto mechanism=scene.value("mechanisms").toObject().value("sieve_drive").toObject();
        if(mechanism.isEmpty())return fail(error,"Sifter requires mechanisms.sieve_drive");
        const auto roles=mechanism.value("parts").toObject();
        for(const auto& role:{"crank","rod","follower","slider"}){
            const QMap<QString,QString> expected={{"crank","sieve_crank"},{"rod","sieve_rod"},
                  {"follower","sieve_follower"},{"slider","sieve_carriage"}};
            if(roles.value(role)!=expected.value(role))
                return fail(error,"Sifter sieve_drive role must use "+expected.value(role));
        }
    }
    if(machine=="bronze_stamp_mill"){
        int heads=0;for(const auto& name:stampHeads())heads+=int(components.contains(name));
        if(heads!=0&&heads!=9)return fail(error,"Stamp Mill head set must contain all nine parts or none");
    }
    if(machine!="bronze_stamp_mill" && !scene.value("belt_loops").toObject().isEmpty()
       && warnings)
        warnings->append("Java renderer for "+machine+" does not currently render generic belt_loops");
    if(!scene.contains("format") && warnings)
        warnings->append("Scene should declare magneticraft2:visual_animation for third-party namespace registration");
    error.clear();return true;
}
bool VisualContract::importPair(const QString& machine,const QByteArray& mb,const QByteArray& sb,
                                QJsonObject& manifest,QJsonObject& scene,QString& error,QStringList* warnings){
    QJsonObject m,s;
    if(!parseObject(mb,m,error)||!parseObject(sb,s,error)||
       !validatePair(machine,m,s,error,warnings))return false;
    manifest=m;scene=s;return true;
}
bool VisualContract::exportPair(const QString& directory,const QString& machine,
                                const QJsonObject& manifest,const QJsonObject& scene,
                                QString& error,QStringList* warnings){
    if(!validatePair(machine,manifest,scene,error,warnings))return false;
    const QString manifestPath=QDir(directory).filePath("assets/magneticraft2/machine_visuals/"+machine+".json");
    const QString sceneId=manifest.value("animation").toString();
    const QString scenePath=QDir(directory).filePath("assets/"+sceneId.section(':',0,0)+
                                        "/animations/"+sceneId.section(':',1)+".json");
    const QString metadataPath=QDir(directory).filePath("pack.mcmeta");
    if(QFileInfo::exists(metadataPath)){
        QFile existing(metadataPath);QJsonObject metadata;
        if(!existing.open(QIODevice::ReadOnly)||!parseObject(existing.readAll(),metadata,error) ||
           metadata.value("pack").toObject().value("pack_format").toInt(-1)!=15)
            return fail(error,"Existing pack.mcmeta is not a Forge 1.20.1 format-15 pack; choose a new directory");
    }
    if(!writeFile(scenePath,scene,error)||!writeFile(manifestPath,manifest,error))return false;
    if(!QFileInfo::exists(metadataPath) && !writeFile(metadataPath,QJsonObject{{"pack",QJsonObject{
          {"pack_format",15},{"description","MGC2 Studio machine presentation override"}}}},error))return false;
    if(warnings)warnings->append("Presentation override only: referenced models/textures come from the installed mod and game. Test on the actual machine.");
    return true;
}

QJsonObject VisualContract::sample(const QJsonObject& manifest,const QJsonObject& scene,
                 const QMap<QString,double>& physicalAngles,bool running,bool overloaded,
                 bool worn,int wearStage,QString& error,
                 const QMap<QString,double>& physicalScalarValues,
                 const QMap<QString,QString>& physicalItemValues){
    const QString machine=manifest.value("_studio_machine").toString();
    QStringList warnings;
    if(machine.isEmpty() ? !validateScene(scene,error)
       : !validatePair(machine,manifest,scene,error,&warnings))return {};
    // Preflight every declared binding, including unused output channels. An
    // empty item is valid; an unavailable channel is not (same Java fallback).
    const auto scalarAliases=manifest.value("scalar_channels").toObject();
    for(auto it=scalarAliases.begin();it!=scalarAliases.end();++it){
        const auto source=it.value().toString();
        const double value=physicalScalarValues.value(source);
        if(!physicalScalarValues.contains(source)||!std::isfinite(value)||value<0||value>1){
            fail(error,"Missing/invalid normalized preview scalar: "+source);return {};
        }
    }
    const auto itemAliases=manifest.value("item_channels").toObject();
    for(auto it=itemAliases.begin();it!=itemAliases.end();++it)
        if(!physicalItemValues.contains(it.value().toString())){
            fail(error,"Unavailable preview item channel: "+it.value().toString());return {};
        }
    QMap<QString,double> angles;
    const auto aliases=manifest.value("angle_channels").toObject();
    const auto inputs=scene.value("inputs").toObject();
    for(auto it=inputs.begin();it!=inputs.end();++it){
        const QString alias=it.value().toObject().value("module").toString();
        if(it.value().toObject().value("source")=="machine.progress_normalized"){
            angles[it.key()]=physicalScalarValues.value(scalarAliases.value(alias).toString());
            continue;
        }
        const QString source=aliases.value(alias).toString();
        if(!physicalAngles.contains(source)||!std::isfinite(physicalAngles.value(source))){
            fail(error,"Missing finite physical preview source: "+source);return {};
        }
        angles[it.key()]=physicalAngles.value(source);
    }
    QMap<QString,QJsonObject> chosen;
    QMap<QString,int> chosenRotation,chosenTranslation,chosenTransform;
    const auto animations=scene.value("animations").toObject();
    for(auto it=animations.begin();it!=animations.end();++it){
        for(const auto& raw:it.value().toObject().value("tracks").toArray()){
            const auto track=raw.toObject();
            const QString when=track.value("when").toString("always");
            if(!isActive(when,running,overloaded,worn))continue;
            const QString target=track.value("target").toString();
            const bool rotation=track.value("property")=="rotation";
            const bool transform=track.value("property")=="transform_keyframes";
            auto& priorities=transform?chosenTransform:rotation?chosenRotation:chosenTranslation;
            if(priorities.value(target)>=priority(when))continue;
            priorities[target]=priority(when);
            if(transform){
                const double progress=angles.value(track.value("input").toString());
                const auto keys=track.value("keyframes").toArray();
                int next=1;
                while(next<keys.size()-1 && progress>keys[next].toObject().value("time").toDouble())++next;
                const auto a=keys[next-1].toObject(),b=keys[next].toObject();
                const double f=(progress-a.value("time").toDouble())/
                    (b.value("time").toDouble()-a.value("time").toDouble());
                auto interpolate=[&](const char* field){
                    const auto av=a.value(field).toArray(),bv=b.value(field).toArray();
                    QJsonArray result;
                    for(int axis=0;axis<3;++axis){
                        const double x=av.size()==3?av[axis].toDouble():0;
                        const double y=bv.size()==3?bv[axis].toDouble():0;
                        result.append(x+(y-x)*f);
                    }
                    return result;
                };
                auto output=chosen.value(target);
                output["progress_transform"]=QJsonObject{{"position",interpolate("position")},
                                                         {"rotation",interpolate("rotation")}};
                chosen[target]=output;
                continue;
            }
            const double degrees=angles.value(track.value("input").toString())*
                track.value("scale").toDouble(1)+track.value("phase_degrees").toDouble();
            const auto value=track.value("axis");
            QString axisName;int sign=1;
            if(value.isString()){
                axisName=value.toString();
                if(axisName.startsWith('-')){sign=-1;axisName.remove(0,1);}
            }else{
                const auto array=value.toArray();
                for(int k=0;k<3;k++)if(array[k].toDouble()!=0){
                    axisName=QString("xyz").mid(k,1);
                    sign=array[k].toDouble()<0?-1:1;break;
                }
            }
            auto output=chosen.value(target);
            if(rotation)output["rotation"]=QJsonObject{{"axis",axisName},{"degrees",sign*degrees}};
            else{
                const double wave=track.value("waveform")=="cosine"
                    ?std::cos(degrees*3.141592653589793/180.0)
                    :std::sin(degrees*3.141592653589793/180.0);
                const double travel=track.value("distance").toDouble()*
                  (track.value("bias").toDouble(0)+track.value("amplitude").toDouble(1)*wave);
                output["translation"]=QJsonObject{{"axis",axisName},{"blocks",sign*travel}};
            }
            chosen[target]=output;
        }
    }
    QJsonObject mechanisms;
    const auto defs=scene.value("mechanisms").toObject();
    for(auto it=defs.begin();it!=defs.end();++it){
        const auto m=it.value().toObject();
        const double r=m.value("radius").toDouble(),length=m.value("rod_length").toDouble();
        const double angle=angles.value(m.value("input").toString())+m.value("phase_degrees").toDouble();
        const double theta=angle*3.141592653589793/180.0;
        const auto center=m.value("center").toArray();
        const double cy=center[1].toDouble(),cz=center[2].toDouble();
        const double lateral=r*std::cos(theta),pinY=cy+lateral,pinZ=cz+r*std::sin(theta);
        const double followerZ=pinZ+std::sqrt(length*length-lateral*lateral);
        mechanisms[it.key()]=QJsonObject{
            {"crank_angle_degrees",angle},{"pin_y",pinY},{"pin_z",pinZ},
            {"rod_angle_degrees",std::asin(lateral/length)*180.0/3.141592653589793},
            {"follower_z",followerZ},{"stroke_z",followerZ-cz-length}};
    }
    QJsonObject belts;
    const auto beltDefinitions=scene.value("belt_loops").toObject();
    for(auto it=beltDefinitions.begin();it!=beltDefinitions.end();++it){
        const auto b=it.value().toObject();
        const double shaftDegrees=angles.value(b.value("input").toString());
        const double distance=shaftDegrees*3.141592653589793/180.0*
            b.value("drive_radius").toDouble(b.value("start_radius").toDouble())*
            b.value("speed_scale").toDouble(1)+b.value("texture_offset").toDouble();
        belts[it.key()]=QJsonObject{{"surface_distance_blocks",distance},
             {"repeat_blocks",b.value("texture_repeat")},{"texture",b.value("texture")}};
    }
    const auto comps=scene.value("components").toObject();
    QJsonObject out;
    for(auto it=comps.begin();it!=comps.end();++it){
        const auto part=it.value().toObject();
        auto pose=chosen.value(it.key());
        pose["visible"]=isActive(part.value("visible_when").toString("always"),running,overloaded,worn);
        pose["model"]=part.value("model");
        if(part.contains("item")){
            const auto item=part.value("item").toObject();
            const auto source=itemAliases.value(item.value("input").toString()).toString();
            pose["item"]=item;
            pose["item_source"]=source;
            pose["preview_item"]=physicalItemValues.value(source);
        }
        const auto variants=part.value("model_variants").toObject();
        if(!variants.isEmpty()){
            const auto variant=variants.value("models").toObject().value(QString::number(wearStage));
            if(!variant.isUndefined())pose["model"]=variant;
        }
        pose["model_offset"]=part.value("model_offset");
        pose["pivot"]=part.value("pivot");
        if(part.contains("parent"))pose["parent"]=part.value("parent");
        if(part.contains("static_rotation"))pose["static_rotation"]=part.value("static_rotation");
        out[it.key()]=pose;
    }
    error.clear();
    return QJsonObject{{"components",out},{"mechanisms",mechanisms},{"belt_loops",belts},
       {"states",QJsonObject{{"running",running},{"overloaded",overloaded},{"worn",worn}}},
       {"wear_stage",wearStage}};
}
}
