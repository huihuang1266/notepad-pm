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
    // Cohesive Fluent/Lucide-inspired palette matched to light & dark toolbars
    const QColor fg = darkMode ? QColor(0xDC, 0xDC, 0xDC) : QColor(0x2F, 0x35, 0x42);
    const QColor blue = darkMode ? QColor(0x56, 0x9C, 0xD6) : QColor(0x1D, 0x6F, 0xD8);
    const QColor teal = darkMode ? QColor(0x4E, 0xC9, 0xB0) : QColor(0x0D, 0x94, 0x88);
    const QColor amber = darkMode ? QColor(0xF5, 0xB0, 0x41) : QColor(0xE6, 0x7E, 0x22);
    const QColor red = darkMode ? QColor(0xF1, 0x6A, 0x6A) : QColor(0xD1, 0x34, 0x38);
    const QColor green = darkMode ? QColor(0x6C, 0xC6, 0x72) : QColor(0x1E, 0x8E, 0x3E);
    const QColor purple = darkMode ? QColor(0xC5, 0x86, 0xC0) : QColor(0x7E, 0x3A, 0xF2);

    // Draw on a logical 24x24 grid
    QPen pen(fg, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    auto setPenColor = [&](const QColor& c, qreal w = 1.85) {
        pen.setColor(c);
        pen.setWidthF(w);
        p.setPen(pen);
    };

    switch (kind) {
    case ToolIcon::NewFile: {
        // Document with folded corner + small green plus badge
        QPainterPath doc;
        doc.moveTo(6, 3);
        doc.lineTo(14, 3);
        doc.lineTo(19, 8);
        doc.lineTo(19, 20);
        doc.lineTo(6, 20);
        doc.closeSubpath();
        p.setBrush(darkMode ? QColor(0x2B, 0x30, 0x3A) : QColor(0xFF, 0xFF, 0xFF));
        p.drawPath(doc);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(14, 3), QPointF(14, 8));
        p.drawLine(QPointF(14, 8), QPointF(19, 8));
        setPenColor(green, 2.0);
        p.drawLine(QPointF(12.5, 11.5), QPointF(12.5, 16.5));
        p.drawLine(QPointF(10, 14), QPointF(15, 14));
        break;
    }
    case ToolIcon::OpenFile: {
        // Crisp open folder with warm amber fill
        QPainterPath back;
        back.moveTo(3, 6);
        back.lineTo(9.5, 6);
        back.lineTo(11.5, 8.5);
        back.lineTo(20, 8.5);
        back.lineTo(20, 19);
        back.lineTo(3, 19);
        back.closeSubpath();
        setPenColor(amber, 1.75);
        p.setBrush(darkMode ? QColor(0x5B, 0x45, 0x20) : QColor(0xFD, 0xE6, 0xBA));
        p.drawPath(back);
        QPainterPath flap;
        flap.moveTo(3, 19);
        flap.lineTo(5.6, 11.5);
        flap.lineTo(21.5, 11.5);
        flap.lineTo(19.2, 19);
        flap.closeSubpath();
        p.setBrush(darkMode ? QColor(0x80, 0x5E, 0x24) : QColor(0xFA, 0xC8, 0x70));
        p.drawPath(flap);
        break;
    }
    case ToolIcon::Workspace: {
        // Side tree panel icon
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        p.drawLine(QPointF(9, 4), QPointF(9, 20));
        setPenColor(teal, 1.9);
        p.drawLine(QPointF(5.2, 8.5), QPointF(7.0, 8.5));
        p.drawLine(QPointF(5.2, 12), QPointF(7.0, 12));
        p.drawLine(QPointF(5.2, 15.5), QPointF(7.0, 15.5));
        setPenColor(fg, 1.6);
        p.drawLine(QPointF(12, 9), QPointF(18, 9));
        p.drawLine(QPointF(12, 12.5), QPointF(16.5, 12.5));
        p.drawLine(QPointF(12, 16), QPointF(17.5, 16));
        break;
    }
    case ToolIcon::Save: {
        // Classic crisp blue floppy disk
        QPainterPath disk;
        disk.moveTo(4, 4);
        disk.lineTo(16.5, 4);
        disk.lineTo(20, 7.5);
        disk.lineTo(20, 20);
        disk.lineTo(4, 20);
        disk.closeSubpath();
        setPenColor(blue, 1.8);
        p.setBrush(darkMode ? QColor(0x23, 0x4A, 0x75) : QColor(0xD8, 0xEA, 0xFC));
        p.drawPath(disk);
        p.setBrush(darkMode ? QColor(0x1E, 0x24, 0x30) : QColor(0xFF, 0xFF, 0xFF));
        p.drawRect(QRectF(7.5, 4, 7.5, 5.5));
        p.drawRect(QRectF(7, 13, 10, 7));
        p.drawLine(QPointF(12.5, 5.5), QPointF(12.5, 8));
        break;
    }
    case ToolIcon::SaveAll: {
        // Stacked double floppy disks
        setPenColor(blue, 1.6);
        p.drawPolyline(QPolygonF({QPointF(7, 3), QPointF(18, 3), QPointF(21, 6), QPointF(21, 17)}));
        QPainterPath front;
        front.moveTo(3, 7);
        front.lineTo(14.5, 7);
        front.lineTo(17.5, 10);
        front.lineTo(17.5, 21);
        front.lineTo(3, 21);
        front.closeSubpath();
        p.setBrush(darkMode ? QColor(0x23, 0x4A, 0x75) : QColor(0xD8, 0xEA, 0xFC));
        p.drawPath(front);
        p.setBrush(darkMode ? QColor(0x1E, 0x24, 0x30) : QColor(0xFF, 0xFF, 0xFF));
        p.drawRect(QRectF(6, 7, 6.5, 4.5));
        p.drawRect(QRectF(6, 15, 8.5, 6));
        break;
    }
    case ToolIcon::CloseTab: {
        // Clean red X
        setPenColor(red, 2.1);
        p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
        p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
        break;
    }
    case ToolIcon::Undo: {
        // Curved left undo arrow
        setPenColor(fg, 1.9);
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
        // Curved right redo arrow
        setPenColor(fg, 1.9);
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
    case ToolIcon::Find: {
        // Crisp magnifying glass
        setPenColor(blue, 2.0);
        p.drawEllipse(QPointF(10.5, 10.5), 5.8, 5.8);
        p.drawLine(QPointF(14.8, 14.8), QPointF(19.8, 19.8));
        break;
    }
    case ToolIcon::Replace: {
        // Magnifying glass + amber replace swap arrows
        setPenColor(blue, 1.85);
        p.drawEllipse(QPointF(9.5, 9.5), 5.0, 5.0);
        p.drawLine(QPointF(13.2, 13.2), QPointF(16.2, 16.2));
        setPenColor(amber, 1.9);
        p.drawLine(QPointF(14, 19.5), QPointF(20.5, 19.5));
        p.drawLine(QPointF(18.2, 17.2), QPointF(20.5, 19.5));
        p.drawLine(QPointF(18.2, 21.6), QPointF(20.5, 19.5));
        break;
    }
    case ToolIcon::DualView: {
        // Side-by-side split pane icon
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        setPenColor(blue, 1.9);
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        setPenColor(teal, 1.5);
        p.drawLine(QPointF(5.5, 8.5), QPointF(9.5, 8.5));
        p.drawLine(QPointF(5.5, 12), QPointF(9.5, 12));
        p.drawLine(QPointF(14.5, 8.5), QPointF(18.5, 8.5));
        p.drawLine(QPointF(14.5, 12), QPointF(18.5, 12));
        break;
    }
    case ToolIcon::SyncScroll: {
        // Linked up-down synchronized arrows
        setPenColor(teal, 1.9);
        p.drawLine(QPointF(8, 5), QPointF(8, 19));
        p.drawLine(QPointF(5.5, 7.8), QPointF(8, 5));
        p.drawLine(QPointF(10.5, 7.8), QPointF(8, 5));
        p.drawLine(QPointF(16, 5), QPointF(16, 19));
        p.drawLine(QPointF(13.5, 16.2), QPointF(16, 19));
        p.drawLine(QPointF(18.5, 16.2), QPointF(16, 19));
        setPenColor(fg, 1.5);
        p.drawLine(QPointF(9.5, 12), QPointF(14.5, 12));
        break;
    }
    case ToolIcon::DiffCompare: {
        // Red minus on left, green plus on right (diff highlight)
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2.2, 2.2);
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
        setPenColor(red, 2.0);
        p.drawLine(QPointF(5.2, 12), QPointF(9.8, 12));
        setPenColor(green, 2.0);
        p.drawLine(QPointF(14.2, 12), QPointF(18.8, 12));
        p.drawLine(QPointF(16.5, 9.7), QPointF(16.5, 14.3));
        break;
    }
    case ToolIcon::WordWrap: {
        // Wrapped paragraph line with return arrow
        setPenColor(fg, 1.85);
        p.drawLine(QPointF(4, 6), QPointF(20, 6));
        QPainterPath wrap;
        wrap.moveTo(4, 11.5);
        wrap.lineTo(16.5, 11.5);
        wrap.cubicTo(20.5, 11.5, 20.5, 17, 16.5, 17);
        wrap.lineTo(11.5, 17);
        p.drawPath(wrap);
        setPenColor(blue, 1.85);
        p.drawLine(QPointF(13.8, 14.8), QPointF(11.2, 17));
        p.drawLine(QPointF(13.8, 19.2), QPointF(11.2, 17));
        setPenColor(fg, 1.85);
        p.drawLine(QPointF(4, 17), QPointF(8.5, 17));
        break;
    }
    case ToolIcon::Whitespace: {
        // Classic pilcrow (¶) symbol
        setPenColor(purple, 1.85);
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
    case ToolIcon::DarkMode: {
        // Sleek crescent moon
        QPainterPath moon;
        moon.moveTo(14.5, 4.2);
        moon.cubicTo(8.5, 4.5, 5.2, 9.5, 6.2, 14.5);
        moon.cubicTo(7.2, 19.5, 12.8, 21.5, 17.5, 18.8);
        moon.cubicTo(18.6, 18.2, 19.4, 17.2, 19.8, 16.0);
        moon.cubicTo(15.2, 16.6, 11.4, 13.5, 11.8, 8.8);
        moon.cubicTo(12.0, 6.8, 13.1, 5.2, 14.5, 4.2);
        setPenColor(purple, 1.8);
        p.setBrush(QColor(0xC5, 0xB3, 0xF5));
        p.drawPath(moon);
        break;
    }
    case ToolIcon::LightMode: {
        // Bright warm sun
        setPenColor(amber, 1.9);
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
    }
    case ToolIcon::Print: {
        // Clean desktop printer icon
        p.drawRect(QRectF(7, 3.5, 10, 5.5));
        p.setBrush(darkMode ? QColor(0x3A, 0x40, 0x4C) : QColor(0xE8, 0xEE, 0xF5));
        p.drawRoundedRect(QRectF(3.5, 9, 17, 7.5), 1.8, 1.8);
        p.setBrush(darkMode ? QColor(0x25, 0x29, 0x32) : QColor(0xFF, 0xFF, 0xFF));
        p.drawRect(QRectF(7, 13.5, 10, 7));
        setPenColor(blue, 1.5);
        p.drawLine(QPointF(9, 16), QPointF(15, 16));
        p.drawLine(QPointF(9, 18.5), QPointF(13.5, 18.5));
        break;
    }
    case ToolIcon::Rename: {
        // Text I-beam / pencil rename glyph
        setPenColor(amber, 1.9);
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
    icon.addPixmap(renderAtScale(kind, darkMode, 20, 1.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 20, 2.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 24, 1.0));
    icon.addPixmap(renderAtScale(kind, darkMode, 24, 2.0));
    return icon;
}

} // namespace nppm
