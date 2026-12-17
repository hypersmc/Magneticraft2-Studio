#pragma once
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

namespace studio {
enum class Glyph { Home, Cube, Build, UV, Animate, Open, Save, Export, Plus, Recent,
                   Select, Draw, Move, Rotate, Resize, Folder, Eye, EyeOff, Frame, Search, Copy, Trash };
inline QIcon studioIcon(Glyph glyph, QColor color=QColor("#c5d1dc")) {
    QPixmap pix(48,48);pix.fill(Qt::transparent);
    QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);p.scale(2,2);
    p.setPen(QPen(color,1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    auto path=[&](std::initializer_list<QPointF> points){
        QPolygonF poly;for(auto v:points)poly<<v;p.drawPolyline(poly);
    };
    auto cube=[&](){path({{12,3},{21,8},{21,16},{12,21},{3,16},{3,8},{12,3}});
        path({{3,8},{12,13},{21,8}});path({{12,13},{12,21}});};
    switch(glyph){
    case Glyph::Home:path({{2,11},{12,3},{22,11}});path({{5,9},{5,21},{10,21},{10,14},{14,14},{14,21},{19,21},{19,9}});break;
    case Glyph::Cube:cube();break;
    case Glyph::Build:p.drawRect(QRectF(3,3,7,7));p.drawRect(QRectF(14,3,7,7));p.drawRect(QRectF(3,14,7,7));p.drawRect(QRectF(14,14,7,7));break;
    case Glyph::UV:path({{8,3},{16,3},{16,8},{21,8},{21,16},{16,16},{16,21},{8,21},{8,16},{3,16},{3,8},{8,8},{8,3}});break;
    case Glyph::Animate:p.drawRect(QRectF(3,5,18,14));path({{9,9},{16,12},{9,15},{9,9}});break;
    case Glyph::Folder:path({{3,20},{3,5},{10,5},{13,8},{21,8},{21,20},{3,20}});break;
    case Glyph::Open:path({{3,20},{3,5},{10,5},{13,8},{21,8}});path({{3,20},{7,11},{23,11},{19,20},{3,20}});break;
    case Glyph::Save:path({{4,3},{17,3},{21,7},{21,21},{3,21},{3,3},{4,3}});p.drawRect(QRectF(7,3,9,6));p.drawRect(QRectF(7,14,10,7));break;
    case Glyph::Export:path({{8,9},{4,9},{4,21},{20,21},{20,9},{16,9}});path({{12,3},{12,15}});path({{8,7},{12,3},{16,7}});break;
    case Glyph::Plus:path({{5,12},{19,12}});path({{12,5},{12,19}});break;
    case Glyph::Recent:p.drawEllipse(QRectF(3,3,18,18));path({{12,6},{12,12},{16,14}});break;
    case Glyph::Select:path({{5,3},{5,20},{10,15},{14,22},{17,20},{13,13},{20,12},{5,3}});break;
    case Glyph::Draw:cube();path({{17,3},{23,3}});path({{20,0},{20,6}});break;
    case Glyph::Move:path({{12,2},{12,22}});path({{2,12},{22,12}});path({{9,5},{12,2},{15,5}});path({{9,19},{12,22},{15,19}});path({{5,9},{2,12},{5,15}});path({{19,9},{22,12},{19,15}});break;
    case Glyph::Rotate:p.drawArc(QRectF(4,4,16,16),35*16,292*16);path({{17,3},{20,8},{14,8}});break;
    case Glyph::Resize:path({{4,4},{4,10}});path({{4,4},{10,4}});path({{20,20},{14,20}});path({{20,20},{20,14}});path({{4,4},{20,20}});break;
    case Glyph::Eye:case Glyph::EyeOff:{QPainterPath eye;eye.moveTo(2,12);eye.quadTo(12,1,22,12);eye.quadTo(12,23,2,12);p.drawPath(eye);p.drawEllipse(QRectF(9,9,6,6));if(glyph==Glyph::EyeOff)path({{4,3},{20,21}});break;}
    case Glyph::Frame:path({{3,9},{3,3},{9,3}});path({{15,3},{21,3},{21,9}});path({{21,15},{21,21},{15,21}});path({{9,21},{3,21},{3,15}});break;
    case Glyph::Search:p.drawEllipse(QRectF(3,3,13,13));path({{14,14},{21,21}});break;
    case Glyph::Copy:p.drawRect(QRectF(8,8,13,13));path({{5,16},{3,16},{3,3},{16,3},{16,5}});break;
    case Glyph::Trash:path({{4,6},{20,6}});path({{6,6},{7,21},{17,21},{18,6}});path({{9,6},{9,3},{15,3},{15,6}});break;
    }
    p.end();pix.setDevicePixelRatio(2);
    return QIcon(pix);
}
inline QIcon studioBrand(){return QIcon(":/studio/ui/gear.png");}
}
