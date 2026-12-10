#pragma once

#include <QByteArray>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace campus::ui {

/**
 * @brief Generates crisp vector SVG icons in memory with zero external icon dependencies.
 */
class IconHelper {
public:
    static QIcon svgIcon(const QString& svgPathData, const QString& colorHex = "#E2E8F0", int size = 20) {
        const QString svg = QString(
            "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' "
            "fill='none' stroke='%1' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'>"
            "%2</svg>")
            .arg(colorHex, svgPathData);

        QByteArray data = svg.toUtf8();
        QSvgRenderer renderer(data);
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        return QIcon(pixmap);
    }

    static QIcon dashboard(const QString& c = "#A5B4FC") {
        return svgIcon("<rect x='3' y='3' width='7' height='9' rx='1'/><rect x='14' y='3' width='7' height='5' rx='1'/><rect x='14' y='12' width='7' height='9' rx='1'/><rect x='3' y='16' width='7' height='5' rx='1'/>", c);
    }
    static QIcon search(const QString& c = "#22D3EE") {
        return svgIcon("<circle cx='11' cy='11' r='8'/><line x1='21' y1='21' x2='16.65' y2='16.65'/>", c);
    }
    static QIcon lost(const QString& c = "#F43F5E") {
        return svgIcon("<circle cx='12' cy='12' r='10'/><line x1='12' y1='8' x2='12' y2='12'/><line x1='12' y1='16' x2='12.01' y2='16'/>", c);
    }
    static QIcon found(const QString& c = "#10B981") {
        return svgIcon("<path d='M22 11.08V12a10 10 0 1 1-5.93-9.14'/><polyline points='22 4 12 14.01 9 11.01'/>", c);
    }
    static QIcon plus(const QString& c = "#FFFFFF") {
        return svgIcon("<circle cx='12' cy='12' r='10'/><line x1='12' y1='8' x2='12' y2='16'/><line x1='8' y1='12' x2='16' y2='12'/>", c);
    }
    static QIcon claim(const QString& c = "#F59E0B") {
        return svgIcon("<path d='M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z'/><polyline points='14 2 14 8 20 8'/><line x1='16' y1='13' x2='8' y2='13'/><line x1='16' y1='17' x2='8' y2='17'/>", c);
    }
    static QIcon shield(const QString& c = "#22D3EE") {
        return svgIcon("<path d='M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z'/>", c);
    }
    static QIcon history(const QString& c = "#A5B4FC") {
        return svgIcon("<polyline points='1 4 1 10 7 10'/><path d='M3.51 15a9 9 0 1 0 2.13-9.36L1 10'/>", c);
    }
    static QIcon lab(const QString& c = "#22D3EE") {
        return svgIcon("<path d='M9 3h6'/><path d='M10 3v6l-5 9a2 2 0 0 0 1.7 3h10.6a2 2 0 0 0 1.7-3l-5-9V3'/>", c);
    }
    static QIcon chart(const QString& c = "#A5B4FC") {
        return svgIcon("<line x1='18' y1='20' x2='18' y2='10'/><line x1='12' y1='20' x2='12' y2='4'/><line x1='6' y1='20' x2='6' y2='14'/>", c);
    }
    static QIcon inventory(const QString& c = "#A5B4FC") {
        return svgIcon("<path d='M21 16V8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16z'/><polyline points='3.27 6.96 12 12.01 20.73 6.96'/><line x1='12' y1='22.08' x2='12' y2='12'/>", c);
    }
    static QIcon logout(const QString& c = "#CBD5E1") {
        return svgIcon("<path d='M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4'/><polyline points='16 17 21 12 16 7'/><line x1='21' y1='12' x2='9' y2='12'/>", c);
    }
};

} // namespace campus::ui
