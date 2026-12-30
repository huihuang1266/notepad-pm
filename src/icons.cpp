#include "icons.hpp"

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>

namespace nppm {

namespace {

void drawIconShape(QPainter& p, ToolIcon kind, bool darkMode) {
    const QColor fg = darkMode ? QColor(0xDC, 0xDC, 0xDC) : QColor(0x2F, 0x35, 0x42);
    const QColor muted = darkMode ? QColor(0x9A, 0xA0, 0xAC) : QColor(0x6B, 0x72, 0x80);
    const QColor blue = darkMode ? QColor(0x56, 0x9C, 0xD6) : QColor(0x1D, 0x6F, 0xD8);
    const QColor teal = darkMode ? QColor(0x4E, 0xC9, 0xB0) : QColor(0x0D, 0x94, 0x88);
    const QColor amber = darkMode ? QColor(0xF5, 0xB0, 0x41) : QColor(0xE6, 0x7E, 0x22);
    const QColor red = darkMode ? QColor(0xF1, 0x6A, 0x6A) : QColor(0xD1, 0x34, 0x38);
    const QColor green = darkMode ? QColor(0x6C, 0xC6, 0x72) : QColor(0x1E, 0x8E, 0x3E);
    const QColor purple = darkMode ? QColor(0xC5, 0x86, 0xC0) : QColor(0x7E, 0x3A, 0xF2);
    const QColor paperFill = darkMode ? QColor(0x2B, 0x30, 0x3A) : QColor(0xFF, 0xFF, 0xFF);
    const QColor blueFill = darkMode ? QColor(0x23, 0x4A, 0x75) : QColor(0xD8, 0xEA, 0xFC);
    const QColor amberFill = darkMode ? QColor(0x5B, 0x45, 0x20) : QColor(0xFD, 0xE6, 0xBA);

    QPen pen(fg, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    auto setPen = [&](const QColor& c, qreal w = 1.85) {
        pen.setColor(c);
        pen.setWidthF(w);
        p.setPen(pen);
    };

    auto drawDoc = [&](qreal x0, qreal y0, qreal x1, qreal y1) {
        QPainterPath doc;
        doc.moveTo(x0, y0);
        doc.lineTo(x1 - 4.5, y0);
        doc.lineTo(x1, y0 + 4.5);
        doc.lineTo(x1, y1);
        doc.lineTo(x0, y1);
        doc.closeSubpath();
        p.setBrush(paperFill);
        p.drawPath(doc);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(x1 - 4.5, y0), QPointF(x1 - 4.5, y0 + 4.5));
        p.drawLine(QPointF(x1 - 4.5, y0 + 4.5), QPointF(x1, y0 + 4.5));
    };

    switch (kind) {
    case ToolIcon::NewFile:
        drawDoc(5.5, 3, 18.5, 20.5);
        setPen(green, 2.0);
        p.drawLine(QPointF(12, 11.5), QPointF(12, 16.5));
        p.drawLine(QPointF(9.5, 14), QPointF(14.5, 14));
        break;

    case ToolIcon::OpenFile:
    case ToolIcon::Workspace: {
        QPainterPath back;
        back.moveTo(3, 6);
        back.lineTo(9.5, 6);
        back.lineTo(11.5, 8.5);
        back.lineTo(20, 8.5);
        back.lineTo(20, 19);
        back.lineTo(3, 19);
        back.closeSubpath();
        setPen(amber, 1.75);
        p.setBrush(amberFill);
        p.drawPath(back);
        QPainterPath flap;
        flap.moveTo(3, 19);
        flap.lineTo(5.6, 11.5);
        flap.lineTo(21.5, 11.5);
        flap.lineTo(19.2, 19);
        flap.closeSubpath();
        p.setBrush(darkMode ? QColor(0x80, 0x5E, 0x24) : QColor(0xFA, 0xC8, 0x70));
        p.drawPath(flap);
        if (kind == ToolIcon::Workspace) {
            setPen(teal, 2.0);
            p.drawLine(QPointF(16.5, 4.5), QPointF(21.5, 4.5));
            p.drawLine(QPointF(19, 2), QPointF(19, 7));
        }
        break;
    }

    case ToolIcon::SidebarToggle:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        p.setBrush(darkMode ? QColor(0x38, 0x45, 0x58) : QColor(0xDB, 0xEA, 0xFE));
        p.drawRect(QRectF(3.5, 4.5, 5.5, 15));
        p.setBrush(Qt::NoBrush);
        setPen(teal, 1.7);
        p.drawLine(QPointF(5.2, 8.5), QPointF(7.2, 8.5));
        p.drawLine(QPointF(5.2, 12), QPointF(7.2, 12));
        p.drawLine(QPointF(5.2, 15.5), QPointF(7.2, 15.5));
        setPen(fg, 1.5);
        p.drawLine(QPointF(12, 9), QPointF(18, 9));
        p.drawLine(QPointF(12, 12.5), QPointF(16.5, 12.5));
        p.drawLine(QPointF(12, 16), QPointF(17.5, 16));
        break;

    case ToolIcon::OpenFolder:
        setPen(amber, 1.8);
        p.setBrush(amberFill);
        p.drawRoundedRect(QRectF(3, 6, 18, 13), 2, 2);
        p.setBrush(Qt::NoBrush);
        setPen(blue, 1.9);
        p.drawLine(QPointF(9, 13), QPointF(16, 13));
        p.drawLine(QPointF(13.5, 10), QPointF(16.5, 13));
        p.drawLine(QPointF(13.5, 16), QPointF(16.5, 13));
        break;

    case ToolIcon::ExternalOpen:
        p.drawRoundedRect(QRectF(4, 6, 13, 14), 2, 2);
        setPen(blue, 1.95);
        p.drawLine(QPointF(11, 13), QPointF(19.5, 4.5));
        p.drawLine(QPointF(14.5, 4.5), QPointF(19.5, 4.5));
        p.drawLine(QPointF(19.5, 4.5), QPointF(19.5, 9.5));
        break;

    case ToolIcon::Reload:
    case ToolIcon::Refresh:
        setPen(teal, 1.95);
        p.drawArc(QRectF(4.5, 4.5, 15, 15), 35 * 16, 285 * 16);
        p.drawLine(QPointF(16.8, 5.2), QPointF(19.5, 9));
        p.drawLine(QPointF(19.5, 9), QPointF(15.2, 9.5));
        break;

    case ToolIcon::Save: {
        QPainterPath disk;
        disk.moveTo(4, 4);
        disk.lineTo(16.5, 4);
        disk.lineTo(20, 7.5);
        disk.lineTo(20, 20);
        disk.lineTo(4, 20);
        disk.closeSubpath();
        setPen(blue, 1.8);
        p.setBrush(blueFill);
        p.drawPath(disk);
        p.setBrush(paperFill);
        p.drawRect(QRectF(7.5, 4, 7.5, 5.5));
        p.drawRect(QRectF(7, 13, 10, 7));
        p.drawLine(QPointF(12.5, 5.5), QPointF(12.5, 8));
        break;
    }

    case ToolIcon::SaveAs: {
        QPainterPath disk;
        disk.moveTo(3, 4);
        disk.lineTo(14.5, 4);
        disk.lineTo(18, 7.5);
        disk.lineTo(18, 19);
        disk.lineTo(3, 19);
        disk.closeSubpath();
        setPen(blue, 1.7);
        p.setBrush(blueFill);
        p.drawPath(disk);
        p.setBrush(paperFill);
        p.drawRect(QRectF(6, 4, 6.5, 5));
        setPen(amber, 2.0);
        p.drawLine(QPointF(12, 20.5), QPointF(21, 11.5));
        break;
    }

    case ToolIcon::SaveCopy:
        setPen(blue, 1.65);
        p.drawRoundedRect(QRectF(8, 3.5, 12, 13), 1.6, 1.6);
        p.setBrush(blueFill);
        p.drawRoundedRect(QRectF(4, 7.5, 12, 13), 1.6, 1.6);
        break;

    case ToolIcon::SaveAll: {
        setPen(blue, 1.6);
        p.drawPolyline(QPolygonF({QPointF(7, 3), QPointF(18, 3), QPointF(21, 6), QPointF(21, 17)}));
        QPainterPath front;
        front.moveTo(3, 7);
        front.lineTo(14.5, 7);
        front.lineTo(17.5, 10);
        front.lineTo(17.5, 21);
        front.lineTo(3, 21);
        front.closeSubpath();
        p.setBrush(blueFill);
        p.drawPath(front);
        p.setBrush(paperFill);
        p.drawRect(QRectF(6, 7, 6.5, 4.5));
        p.drawRect(QRectF(6, 15, 8.5, 6));
        break;
    }

    case ToolIcon::Rename: {
        setPen(amber, 1.9);
        QPainterPath penPath;
        penPath.moveTo(4.5, 19.5);
        penPath.lineTo(5.8, 14.5);
        penPath.lineTo(15.8, 4.5);
        penPath.lineTo(19.5, 8.2);
        penPath.lineTo(9.5, 18.2);
        penPath.closeSubpath();
        p.drawPath(penPath);
        p.drawLine(QPointF(13.5, 6.8), QPointF(17.2, 10.5));
        break;
    }

    case ToolIcon::CloseTab:
        setPen(red, 2.1);
        p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
        p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
        break;

    case ToolIcon::CloseAll:
        p.drawRoundedRect(QRectF(3.5, 5, 13, 12), 1.5, 1.5);
        setPen(red, 2.0);
        p.drawLine(QPointF(11.5, 11.5), QPointF(19.5, 19.5));
        p.drawLine(QPointF(19.5, 11.5), QPointF(11.5, 19.5));
        break;

    case ToolIcon::Trash:
        setPen(red, 1.8);
        p.drawLine(QPointF(4.5, 6.5), QPointF(19.5, 6.5));
        p.drawLine(QPointF(9, 4), QPointF(15, 4));
        p.drawRoundedRect(QRectF(6.5, 6.5, 11, 13.5), 1.6, 1.6);
        p.drawLine(QPointF(10, 10), QPointF(10, 16.5));
        p.drawLine(QPointF(14, 10), QPointF(14, 16.5));
        break;

    case ToolIcon::SessionImport:
        drawDoc(4.5, 3.5, 17.5, 20.5);
        setPen(green, 1.9);
        p.drawLine(QPointF(11, 12.5), QPointF(21, 12.5));
        p.drawLine(QPointF(13.8, 9.8), QPointF(11, 12.5));
        p.drawLine(QPointF(13.8, 15.2), QPointF(11, 12.5));
        break;

    case ToolIcon::SessionExport:
        drawDoc(4.5, 3.5, 17.5, 20.5);
        setPen(blue, 1.9);
        p.drawLine(QPointF(10, 12.5), QPointF(20.5, 12.5));
        p.drawLine(QPointF(17.7, 9.8), QPointF(20.5, 12.5));
        p.drawLine(QPointF(17.7, 15.2), QPointF(20.5, 12.5));
        break;

    case ToolIcon::ReopenClosed:
        setPen(amber, 1.9);
        p.drawArc(QRectF(4.5, 4.5, 15, 15), 25 * 16, 265 * 16);
        p.drawLine(QPointF(5.5, 9), QPointF(4.5, 4.5));
        p.drawLine(QPointF(5.5, 9), QPointF(10, 8.2));
        setPen(fg, 1.6);
        p.drawLine(QPointF(12, 8.5), QPointF(12, 12.5));
        p.drawLine(QPointF(12, 12.5), QPointF(15, 14));
        break;

    case ToolIcon::ClearHistory:
        setPen(muted, 1.8);
        p.drawLine(QPointF(4, 7), QPointF(15, 7));
        p.drawLine(QPointF(4, 12), QPointF(12, 12));
        p.drawLine(QPointF(4, 17), QPointF(10, 17));
        setPen(red, 2.0);
        p.drawLine(QPointF(14.5, 13.5), QPointF(20, 19));
        p.drawLine(QPointF(20, 13.5), QPointF(14.5, 19));
        break;

    case ToolIcon::Print:
        p.drawRect(QRectF(7, 3.5, 10, 5.5));
        p.setBrush(darkMode ? QColor(0x3A, 0x40, 0x4C) : QColor(0xE8, 0xEE, 0xF5));
        p.drawRoundedRect(QRectF(3.5, 9, 17, 7.5), 1.8, 1.8);
        p.setBrush(paperFill);
        p.drawRect(QRectF(7, 13.5, 10, 7));
        setPen(blue, 1.5);
        p.drawLine(QPointF(9, 16), QPointF(15, 16));
        p.drawLine(QPointF(9, 18.5), QPointF(13.5, 18.5));
        break;

    case ToolIcon::Exit:
        setPen(fg, 1.8);
        p.drawPolyline(QPolygonF({QPointF(10.5, 4), QPointF(4.5, 4), QPointF(4.5, 20), QPointF(10.5, 20)}));
        setPen(red, 2.0);
        p.drawLine(QPointF(9, 12), QPointF(20, 12));
        p.drawLine(QPointF(16.8, 8.8), QPointF(20, 12));
        p.drawLine(QPointF(16.8, 15.2), QPointF(20, 12));
        break;

    case ToolIcon::Undo: {
        setPen(fg, 1.9);
        p.drawLine(QPointF(8.5, 5.5), QPointF(4.5, 9.5));
        p.drawLine(QPointF(4.5, 9.5), QPointF(8.5, 13.5));
        QPainterPath arc;
        arc.moveTo(5, 9.5);
        arc.lineTo(14, 9.5);
        arc.cubicTo(19, 9.5, 19.5, 17.5, 14, 17.5);
        arc.lineTo(9.5, 17.5);
        p.drawPath(arc);
        break;
    }

    case ToolIcon::Redo: {
        setPen(fg, 1.9);
        p.drawLine(QPointF(15.5, 5.5), QPointF(19.5, 9.5));
        p.drawLine(QPointF(19.5, 9.5), QPointF(15.5, 13.5));
        QPainterPath arc;
        arc.moveTo(19, 9.5);
        arc.lineTo(10, 9.5);
        arc.cubicTo(5, 9.5, 4.5, 17.5, 10, 17.5);
        arc.lineTo(14.5, 17.5);
        p.drawPath(arc);
        break;
    }

    case ToolIcon::Cut:
        setPen(purple, 1.8);
        p.drawEllipse(QPointF(7, 17.5), 2.7, 2.7);
        p.drawEllipse(QPointF(17, 17.5), 2.7, 2.7);
        setPen(fg, 1.8);
        p.drawLine(QPointF(8.8, 15.2), QPointF(17.5, 4.5));
        p.drawLine(QPointF(15.2, 15.2), QPointF(6.5, 4.5));
        break;

    case ToolIcon::Copy:
        setPen(muted, 1.65);
        p.drawRoundedRect(QRectF(8.5, 3.5, 11, 13.5), 1.6, 1.6);
        setPen(blue, 1.8);
        p.setBrush(paperFill);
        p.drawRoundedRect(QRectF(4.5, 7.5, 11, 13.5), 1.6, 1.6);
        break;

    case ToolIcon::Paste:
        setPen(amber, 1.8);
        p.setBrush(amberFill);
        p.drawRoundedRect(QRectF(5, 5.5, 14, 15), 1.8, 1.8);
        p.setBrush(paperFill);
        p.drawRoundedRect(QRectF(8.5, 3.5, 7, 4), 1.2, 1.2);
        setPen(fg, 1.5);
        p.drawLine(QPointF(8.5, 12), QPointF(15.5, 12));
        p.drawLine(QPointF(8.5, 15.5), QPointF(14, 15.5));
        break;

    case ToolIcon::SelectAll:
        pen.setStyle(Qt::DashLine);
        setPen(blue, 1.7);
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
        pen.setStyle(Qt::SolidLine);
        setPen(fg, 1.6);
        p.drawLine(QPointF(7.5, 9), QPointF(16.5, 9));
        p.drawLine(QPointF(7.5, 12.5), QPointF(16.5, 12.5));
        p.drawLine(QPointF(7.5, 16), QPointF(13.5, 16));
        break;

    case ToolIcon::DuplicateLine:
        setPen(blue, 1.8);
        p.drawLine(QPointF(4, 7), QPointF(16, 7));
        p.drawLine(QPointF(4, 12), QPointF(16, 12));
        setPen(green, 1.9);
        p.drawLine(QPointF(4, 17), QPointF(16, 17));
        p.drawLine(QPointF(19, 13.5), QPointF(19, 19.5));
        p.drawLine(QPointF(16.5, 16.5), QPointF(21.5, 16.5));
        break;

    case ToolIcon::DeleteLine:
        setPen(fg, 1.8);
        p.drawLine(QPointF(4, 7), QPointF(20, 7));
        setPen(red, 2.0);
        p.drawLine(QPointF(4, 12), QPointF(14, 12));
        p.drawLine(QPointF(16, 9.5), QPointF(20.5, 14.5));
        p.drawLine(QPointF(20.5, 9.5), QPointF(16, 14.5));
        setPen(fg, 1.8);
        p.drawLine(QPointF(4, 17), QPointF(20, 17));
        break;

    case ToolIcon::SortAsc:
        setPen(fg, 1.7);
        p.drawLine(QPointF(4, 7), QPointF(8, 7));
        p.drawLine(QPointF(4, 12), QPointF(11, 12));
        p.drawLine(QPointF(4, 17), QPointF(14, 17));
        setPen(blue, 1.9);
        p.drawLine(QPointF(18, 5), QPointF(18, 19));
        p.drawLine(QPointF(15.5, 16), QPointF(18, 19));
        p.drawLine(QPointF(20.5, 16), QPointF(18, 19));
        break;

    case ToolIcon::SortDesc:
        setPen(fg, 1.7);
        p.drawLine(QPointF(4, 7), QPointF(14, 7));
        p.drawLine(QPointF(4, 12), QPointF(11, 12));
        p.drawLine(QPointF(4, 17), QPointF(8, 17));
        setPen(blue, 1.9);
        p.drawLine(QPointF(18, 5), QPointF(18, 19));
        p.drawLine(QPointF(15.5, 8), QPointF(18, 5));
        p.drawLine(QPointF(20.5, 8), QPointF(18, 5));
        break;

    case ToolIcon::RemoveDupes:
        setPen(fg, 1.7);
        p.drawLine(QPointF(4, 7), QPointF(18, 7));
        setPen(red, 1.7);
        p.drawLine(QPointF(4, 12), QPointF(15, 12));
        setPen(green, 1.7);
        p.drawLine(QPointF(4, 17), QPointF(18, 17));
        break;

    case ToolIcon::TrimSpace:
        setPen(fg, 1.8);
        p.drawLine(QPointF(4, 8), QPointF(12, 8));
        p.drawLine(QPointF(4, 15.5), QPointF(12, 15.5));
        setPen(amber, 1.9);
        p.drawLine(QPointF(16, 4.5), QPointF(16, 19.5));
        break;

    case ToolIcon::UpperCase:
    case ToolIcon::LowerCase: {
        QFont f = p.font();
        f.setBold(true);
        f.setPixelSize(kind == ToolIcon::UpperCase ? 13 : 12);
        p.setFont(f);
        setPen(blue, 1.8);
        p.drawText(QRectF(2, 3, 20, 18), Qt::AlignCenter,
                   kind == ToolIcon::UpperCase ? QStringLiteral("AA") : QStringLiteral("aa"));
        break;
    }

    case ToolIcon::Find:
        setPen(blue, 2.0);
        p.drawEllipse(QPointF(10.5, 10.5), 5.8, 5.8);
        p.drawLine(QPointF(14.8, 14.8), QPointF(19.8, 19.8));
        break;

    case ToolIcon::FindAllOpen:
        setPen(muted, 1.5);
        p.drawRoundedRect(QRectF(3.5, 3.5, 11, 13), 1.4, 1.4);
        p.setBrush(paperFill);
        setPen(blue, 1.9);
        p.drawEllipse(QPointF(13, 13), 4.6, 4.6);
        p.drawLine(QPointF(16.4, 16.4), QPointF(20.5, 20.5));
        break;

    case ToolIcon::FindNext:
        setPen(blue, 2.1);
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(7, 14), QPointF(12, 19));
        p.drawLine(QPointF(17, 14), QPointF(12, 19));
        break;

    case ToolIcon::FindPrev:
        setPen(blue, 2.1);
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(7, 10), QPointF(12, 5));
        p.drawLine(QPointF(17, 10), QPointF(12, 5));
        break;

    case ToolIcon::Replace:
        setPen(blue, 1.85);
        p.drawEllipse(QPointF(9.5, 9.5), 5.0, 5.0);
        p.drawLine(QPointF(13.2, 13.2), QPointF(16.2, 16.2));
        setPen(amber, 1.9);
        p.drawLine(QPointF(14, 19.5), QPointF(20.5, 19.5));
        p.drawLine(QPointF(18.2, 17.2), QPointF(20.5, 19.5));
        p.drawLine(QPointF(18.2, 21.6), QPointF(20.5, 19.5));
        break;

    case ToolIcon::GoToLine:
        setPen(fg, 1.7);
        p.drawLine(QPointF(4, 6.5), QPointF(20, 6.5));
        p.drawLine(QPointF(4, 17.5), QPointF(20, 17.5));
        setPen(teal, 2.0);
        p.drawLine(QPointF(4, 12), QPointF(17, 12));
        p.drawLine(QPointF(13.8, 9), QPointF(17, 12));
        p.drawLine(QPointF(13.8, 15), QPointF(17, 12));
        break;

    case ToolIcon::DualView:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        setPen(blue, 1.9);
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        setPen(teal, 1.5);
        p.drawLine(QPointF(5.5, 8.5), QPointF(9.5, 8.5));
        p.drawLine(QPointF(5.5, 12), QPointF(9.5, 12));
        p.drawLine(QPointF(14.5, 8.5), QPointF(18.5, 8.5));
        p.drawLine(QPointF(14.5, 12), QPointF(18.5, 12));
        break;

    case ToolIcon::SyncScroll:
        setPen(teal, 1.9);
        p.drawLine(QPointF(8, 5), QPointF(8, 19));
        p.drawLine(QPointF(5.5, 7.8), QPointF(8, 5));
        p.drawLine(QPointF(10.5, 7.8), QPointF(8, 5));
        p.drawLine(QPointF(16, 5), QPointF(16, 19));
        p.drawLine(QPointF(13.5, 16.2), QPointF(16, 19));
        p.drawLine(QPointF(18.5, 16.2), QPointF(16, 19));
        setPen(fg, 1.5);
        p.drawLine(QPointF(9.5, 12), QPointF(14.5, 12));
        break;

    case ToolIcon::DiffCompare:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        setPen(red, 2.0);
        p.drawLine(QPointF(5.2, 12), QPointF(9.8, 12));
        setPen(green, 2.0);
        p.drawLine(QPointF(14.2, 12), QPointF(18.8, 12));
        p.drawLine(QPointF(16.5, 9.7), QPointF(16.5, 14.3));
        break;

    case ToolIcon::ClearDiff:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        setPen(muted, 1.7);
        p.drawLine(QPointF(6, 9.5), QPointF(18, 9.5));
        p.drawLine(QPointF(6, 14.5), QPointF(18, 14.5));
        break;

    case ToolIcon::WordWrap: {
        setPen(fg, 1.85);
        p.drawLine(QPointF(4, 6), QPointF(20, 6));
        QPainterPath wrap;
        wrap.moveTo(4, 11.5);
        wrap.lineTo(16.5, 11.5);
        wrap.cubicTo(20.5, 11.5, 20.5, 17, 16.5, 17);
        wrap.lineTo(11.5, 17);
        p.drawPath(wrap);
        setPen(blue, 1.85);
        p.drawLine(QPointF(13.8, 14.8), QPointF(11.2, 17));
        p.drawLine(QPointF(13.8, 19.2), QPointF(11.2, 17));
        setPen(fg, 1.85);
        p.drawLine(QPointF(4, 17), QPointF(8.5, 17));
        break;
    }

    case ToolIcon::Whitespace: {
        setPen(purple, 1.85);
        QPainterPath bowl;
        bowl.moveTo(12, 5);
        bowl.lineTo(9.5, 5);
        bowl.cubicTo(5.8, 5, 5.8, 12, 9.5, 12);
        bowl.lineTo(12, 12);
        p.setBrush(darkMode ? QColor(0x52, 0x36, 0x62) : QColor(0xE8, 0xDA, 0xFA));
        p.drawPath(bowl);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(12, 5), QPointF(12, 19.5));
        p.drawLine(QPointF(16, 5), QPointF(16, 19.5));
        p.drawLine(QPointF(11, 5), QPointF(18, 5));
        break;
    }

    case ToolIcon::ZoomIn:
        setPen(blue, 1.9);
        p.drawEllipse(QPointF(10.5, 10.5), 5.6, 5.6);
        p.drawLine(QPointF(14.6, 14.6), QPointF(19.6, 19.6));
        setPen(green, 1.9);
        p.drawLine(QPointF(10.5, 8), QPointF(10.5, 13));
        p.drawLine(QPointF(8, 10.5), QPointF(13, 10.5));
        break;

    case ToolIcon::ZoomOut:
        setPen(blue, 1.9);
        p.drawEllipse(QPointF(10.5, 10.5), 5.6, 5.6);
        p.drawLine(QPointF(14.6, 14.6), QPointF(19.6, 19.6));
        setPen(red, 1.9);
        p.drawLine(QPointF(8, 10.5), QPointF(13, 10.5));
        break;

    case ToolIcon::ZoomReset:
        setPen(fg, 1.8);
        p.drawEllipse(QPointF(12, 12), 7.2, 7.2);
        p.drawPoint(QPointF(12, 12));
        setPen(blue, 2.0);
        p.drawEllipse(QPointF(12, 12), 2.2, 2.2);
        break;

    case ToolIcon::DarkMode: {
        QPainterPath moon;
        moon.moveTo(14.5, 4.2);
        moon.cubicTo(8.5, 4.5, 5.2, 9.5, 6.2, 14.5);
        moon.cubicTo(7.2, 19.5, 12.8, 21.5, 17.5, 18.8);
        moon.cubicTo(18.6, 18.2, 19.4, 17.2, 19.8, 16.0);
        moon.cubicTo(15.2, 16.6, 11.4, 13.5, 11.8, 8.8);
        moon.cubicTo(12.0, 6.8, 13.1, 5.2, 14.5, 4.2);
        setPen(purple, 1.8);
        p.setBrush(QColor(0xC5, 0xB3, 0xF5));
        p.drawPath(moon);
        break;
    }

    case ToolIcon::LightMode:
        setPen(amber, 1.9);
        p.setBrush(QColor(0xFC, 0xD3, 0x4D));
        p.drawEllipse(QPointF(12, 12), 4.2, 4.2);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(12, 3), QPointF(12, 5.5));
        p.drawLine(QPointF(12, 18.5), QPointF(12, 21));
        p.drawLine(QPointF(3, 12), QPointF(5.5, 12));
        p.drawLine(QPointF(18.5, 12), QPointF(21, 12));
        p.drawLine(QPointF(5.6, 5.6), QPointF(7.4, 7.4));
        p.drawLine(QPointF(16.6, 16.6), QPointF(18.4, 18.4));
        p.drawLine(QPointF(18.4, 5.6), QPointF(16.6, 7.4));
        p.drawLine(QPointF(7.4, 16.6), QPointF(5.6, 18.4));
        break;

    case ToolIcon::Pin:
        setPen(amber, 1.9);
        p.setBrush(amberFill);
        p.drawPolygon(QPolygonF({QPointF(8.5, 4.5), QPointF(15.5, 4.5), QPointF(14.5, 10.5),
                                 QPointF(17.5, 13.5), QPointF(6.5, 13.5), QPointF(9.5, 10.5)}));
        p.drawLine(QPointF(12, 13.5), QPointF(12, 20.5));
        break;

    case ToolIcon::ReadOnly:
        setPen(amber, 1.9);
        p.setBrush(amberFill);
        p.drawRoundedRect(QRectF(5.5, 10.5, 13, 9.5), 2, 2);
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(8, 4.5, 8, 10), 0, 180 * 16);
        p.drawLine(QPointF(8, 9.5), QPointF(8, 10.5));
        p.drawLine(QPointF(16, 9.5), QPointF(16, 10.5));
        break;

    case ToolIcon::CollapseAll:
        setPen(fg, 1.85);
        p.drawLine(QPointF(7.5, 9), QPointF(12, 4.5));
        p.drawLine(QPointF(12, 4.5), QPointF(16.5, 9));
        p.drawLine(QPointF(7.5, 15), QPointF(12, 19.5));
        p.drawLine(QPointF(12, 19.5), QPointF(16.5, 15));
        break;

    case ToolIcon::LocateFile:
        setPen(teal, 1.9);
        p.drawEllipse(QPointF(12, 12), 5.5, 5.5);
        p.drawLine(QPointF(12, 3), QPointF(12, 6.5));
        p.drawLine(QPointF(12, 17.5), QPointF(12, 21));
        p.drawLine(QPointF(3, 12), QPointF(6.5, 12));
        p.drawLine(QPointF(17.5, 12), QPointF(21, 12));
        p.setBrush(teal);
        p.drawEllipse(QPointF(12, 12), 1.6, 1.6);
        break;

    case ToolIcon::UpdateCheck:
        setPen(green, 1.95);
        p.drawArc(QRectF(4.5, 4.5, 15, 15), 40 * 16, 280 * 16);
        p.drawLine(QPointF(12, 8), QPointF(12, 15));
        p.drawLine(QPointF(9, 12.2), QPointF(12, 15));
        p.drawLine(QPointF(15, 12.2), QPointF(12, 15));
        break;

    case ToolIcon::Info:
        setPen(blue, 1.9);
        p.drawEllipse(QPointF(12, 12), 8, 8);
        p.drawLine(QPointF(12, 11), QPointF(12, 16.5));
        p.setBrush(blue);
        p.drawEllipse(QPointF(12, 7.6), 0.9, 0.9);
        break;
    }
}

QPixmap renderAtScale(ToolIcon kind, bool darkMode, int logicalSize, qreal dpr) {
    QPixmap pm(qRound(logicalSize * dpr), qRound(logicalSize * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal scale = logicalSize / 24.0;
    p.scale(scale, scale);
    drawIconShape(p, kind, darkMode);
    return pm;
}

} // namespace

QIcon toolIcon(ToolIcon kind, bool darkMode) {
    QIcon icon;
    icon.addPixmap(renderAtScale(kind, darkMode, 16, 1.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 16, 2.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 20, 1.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 20, 2.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 24, 1.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 24, 2.0));
    return icon;
}

} // namespace nppm
