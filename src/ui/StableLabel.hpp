#pragma once
#include <QLabel>
#include <QPainter>
#include <QHelpEvent>
#include <QToolTip>

// Dynamic status/header text must not renegotiate the surrounding layout.
// Keep the full label text (including for accessibility and tests) and show
// the complete message in a tooltip when clipped.
namespace studio {
class StableLabel final : public QLabel {
public:
    explicit StableLabel(const QString& text,QWidget* parent=nullptr):QLabel(text,parent){
        setTextFormat(Qt::PlainText);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        setMinimumWidth(0);
    }
    QSize sizeHint() const override{return {0,fontMetrics().height()+6};}
    QSize minimumSizeHint() const override{return sizeHint();}
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter painter(this);
        painter.setPen(palette().color(isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::WindowText));
        painter.drawText(contentsRect(),Qt::AlignVCenter|Qt::AlignLeft|Qt::TextSingleLine,
                         fontMetrics().elidedText(text().simplified(),Qt::ElideRight,contentsRect().width()));
    }
    bool event(QEvent* e) override{
        if(e->type()==QEvent::ToolTip){
            auto* help=static_cast<QHelpEvent*>(e);
            QToolTip::showText(help->globalPos(),toolTip().isEmpty()?text():toolTip(),this);
            return true;
        }
        return QLabel::event(e);
    }
};
}
